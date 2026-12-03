#include "ws_client.h"
#include <cstdlib>
#include <thread>

bool WsUrl::parse(const std::string& text, WsUrl& u) {
  size_t i = text.find("://");
  if (i == std::string::npos) return false;
  std::string scheme = text.substr(0, i), rest = text.substr(i + 3);
  if (scheme != "ws" && scheme != "wss") return false;
  u.secure = scheme == "wss";
  u.port = u.secure ? 443 : 80;
  rest = rest.substr(0, rest.find('/'));
  size_t colon = rest.rfind(':');
  if (colon != std::string::npos) {
    int p = std::atoi(rest.c_str() + colon + 1);
    if (p <= 0 || p > 65535) return false;
    u.port = (uint16_t)p;
    rest.resize(colon);
  }
  for (char c : rest) if ((unsigned char)c <= ' ') return false;
  u.host = rest;
  return !rest.empty();
}

bool WsClient::open(const std::string& url) {
  close();
  WsUrl u;
  auto l = std::make_shared<WsLink>();
  if (!WsUrl::parse(url, u) || !WsImpl::prepare(*l)) return false;
  link_ = l;
  std::thread(WsImpl::run, l, u).detach();
  return true;
}

void WsClient::close() {
  if (!link_) return;
  { std::lock_guard<std::mutex> lk(link_->mtx); link_->stop = true; }
  WsImpl::wake(*link_);
  link_.reset();
}

void WsClient::send(Bytes msg, bool realtime) {
  if (!link_ || link_->state == WsLink::Closed) return;
  {
    std::lock_guard<std::mutex> lk(link_->mtx);
    if (realtime && link_->out.size() >= 6) return;  // every packet repeats unacknowledged inputs
    link_->out.push_back(std::move(msg));
  }
  WsImpl::wake(*link_);
}

bool WsClient::recv(Bytes& msg) {
  if (!link_) return false;
  std::lock_guard<std::mutex> lk(link_->mtx);
  if (link_->in.empty()) return false;
  msg = std::move(link_->in.front());
  link_->in.pop_front();
  return true;
}
