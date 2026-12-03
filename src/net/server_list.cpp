#include "server_list.h"
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include "online_proto.h"
#include "packet.h"
#include "session.h"

namespace {
constexpr int MAX_SERVERS = 12, TRIES = 4;
double nowMs() {
  using namespace std::chrono;
  return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}
}  // namespace

std::string ServerList::toUrl(const std::string& text) {
  std::string t;
  for (char c : text) t += (char)std::tolower((unsigned char)c);
  while (!t.empty() && t.back() == '/') t.pop_back();
  // A bare name is a public server behind TLS; with a port it's a plain one on a LAN.
  if (t.find("://") == std::string::npos) t = (t.find(':') == std::string::npos ? "wss://" : "ws://") + t;
  WsUrl u;
  return WsUrl::parse(t, u) ? t : "";
}

std::string ServerList::shortName(const std::string& url) {
  std::string s = url.substr(url.find("://") + 3);
  return toUrl(s) == url ? s : url;
}

std::string ServerList::invite(const std::string& code, const std::string& url) {
  return url == Session::server ? code : code + "@" + shortName(url);
}

bool ServerList::parseInvite(const std::string& text, std::string& code, std::string& url) {
  size_t at = text.find('@');
  code.clear();
  for (char c : text.substr(0, at)) code += (char)std::toupper((unsigned char)c);
  url = at == std::string::npos ? Session::server : toUrl(text.substr(at + 1));
  for (char c : code) if (!std::strchr(Online::CODE_CHARS, c)) return false;
  return code.size() == (size_t)Online::CODE_LEN && !url.empty();
}

void ServerList::load(const std::string& file) {
  file_ = file;
  urls_ = {Session::server};
  sel_ = 0;
  std::ifstream in(file);
  std::string line;
  while (std::getline(in, line)) {  // a leading * marks the selected server
    bool on = !line.empty() && line[0] == '*';
    int keep = sel_;
    if (add(on ? line.substr(1) : line) && !on) sel_ = keep;
  }
}

void ServerList::save() const {
  std::error_code ec;
  std::filesystem::create_directories(std::filesystem::path(file_).parent_path(), ec);
  std::ofstream out(file_);
  for (int i = 1; i < count(); i++) out << (i == sel_ ? "*" : "") << urls_[i] << '\n';
}

bool ServerList::add(const std::string& text) {
  std::string u = text.empty() ? "" : toUrl(text);
  if (u.empty()) return false;
  auto it = std::find(urls_.begin(), urls_.end(), u);
  if (it == urls_.end()) {
    if (count() >= MAX_SERVERS) return false;
    it = urls_.insert(urls_.end(), u);
  }
  sel_ = (int)(it - urls_.begin());
  return true;
}

bool ServerList::removeSelected() {
  if (sel_ == 0) return false;
  urls_.erase(urls_.begin() + sel_);
  sel_ = 0;
  return true;
}

void ServerProbe::start(const std::string& url) {
  ping_ = -1; tries_ = 0; waiting_ = false;
  done_ = !ws_.open(url);
}

void ServerProbe::poll() {
  if (done_) return;
  WsClient::Bytes m;
  while (ws_.recv(m)) {
    if (!waiting_ || m.empty() || m[0] != Online::ROOM) continue;
    int ms = (int)(nowMs() - sent_);
    ping_ = ping_ < 0 ? ms : std::min(ping_, ms);
    waiting_ = false;
    if (++tries_ >= TRIES) { stop(); return; }
  }
  if (ws_.state() == WsLink::Closed) { done_ = true; return; }
  if (ws_.state() != WsLink::Open || waiting_) return;
  m = {Online::CREATE, Pkt::VERSION};
  m.resize(2 + Online::CAND_LEN);
  sent_ = nowMs();
  waiting_ = true;
  ws_.send(m);
}

std::string ServerProbe::text() const {
  if (ping_ >= 0) return std::to_string(ping_) + " MS";
  return done_ ? "OFFLINE" : "CHECKING...";
}
