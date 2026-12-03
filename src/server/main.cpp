// ironvow-server: matchmaking + relay over WebSockets, meant to sit behind a
// Cloudflare tunnel (which adds TLS).  Usage: ironvow-server [port] [bind address]
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include "../net/ws_frame.h"
#include "handshake.h"
#include "hub.h"

namespace {
constexpr size_t MAX_CLIENTS = 400, MAX_PER_IP = 10, RELAY_BACKLOG = 4096, MAX_BACKLOG = 65536;
constexpr double HTTP_TIMEOUT = 10, IDLE_TIMEOUT = 70;

struct Client {
  int fd = -1;
  bool ws = false, closing = false;
  double seen = 0;
  std::string ip, out;
  Ws::Decoder in;
};

double now() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

std::map<int, Client> clients;
Hub hub;

void flush(Client& c) {
  while (!c.out.empty()) {
    ssize_t n = send(c.fd, c.out.data(), c.out.size(), MSG_NOSIGNAL);
    if (n < 0 && errno == EINTR) continue;
    if (n <= 0) { if (errno != EAGAIN) { c.closing = true; c.out.clear(); } return; }
    c.out.erase(0, (size_t)n);
  }
}

void deliver() {
  for (const Hub::Out& o : hub.outbox) {
    auto it = clients.find(o.to);
    if (it == clients.end()) continue;
    Client& c = it->second;
    if (o.realtime && c.out.size() > RELAY_BACKLOG) continue;  // stale packets are worse than lost ones
    Ws::encode(c.out, Ws::BINARY, o.msg.data(), o.msg.size(), 0);
    if (c.out.size() > MAX_BACKLOG) c.closing = true;
    flush(c);
  }
  hub.outbox.clear();
}

void http(Client& c) {
  std::string& b = c.in.buf;
  size_t end = b.find("\r\n\r\n");
  if (end == std::string::npos) { if (b.size() > 8192) c.closing = true; return; }
  std::string req = b.substr(0, end + 4), key = Http::header(req, "Sec-WebSocket-Key");
  b.erase(0, end + 4);
  if (key.empty() || key.size() > 64) {
    c.out += Http::page("Ironvow matchmaking server is online.\nMatches in progress: " + std::to_string(hub.matches()) + "\n");
    c.closing = true;
    return;
  }
  c.ip = Http::header(req, "CF-Connecting-IP");
  size_t sameIp = 0;
  for (const auto& o : clients) sameIp += !c.ip.empty() && o.second.ip == c.ip;
  if (sameIp > MAX_PER_IP) { c.closing = true; return; }
  c.out += Http::upgradeReply(key);
  c.ws = true;
}

void receive(int id, Client& c) {
  char b[8192];
  ssize_t n = recv(c.fd, b, sizeof b, 0);
  if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) { c.closing = true; c.out.clear(); return; }
  if (n < 0) return;
  c.in.buf.append(b, (size_t)n);
  if (!c.ws) http(c);
  while (c.ws && !c.closing) {
    Ws::Decoder::Result r = c.in.next(true);
    if (r == Ws::Decoder::NeedMore) break;
    if (r == Ws::Decoder::Error || c.in.op == Ws::CLOSE) { c.closing = true; break; }
    c.seen = now();
    if (c.in.op == Ws::PING) Ws::encode(c.out, Ws::PONG, c.in.msg.data(), c.in.msg.size(), 0);
    if (c.in.op == Ws::BINARY && !hub.message(id, c.in.msg)) c.closing = true;
  }
}
}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGPIPE, SIG_IGN);
  int port = argc > 1 ? std::atoi(argv[1]) : 8791;
  const char* bindTo = argc > 2 ? argv[2] : "127.0.0.1";
  int ls = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0), one = 1;
  setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons((uint16_t)port);
  if (port <= 0 || port > 65535 || inet_pton(AF_INET, bindTo, &a.sin_addr) != 1 ||
      bind(ls, (sockaddr*)&a, sizeof a) != 0 || listen(ls, 64) != 0) {
    std::fprintf(stderr, "ironvow-server: cannot listen on %s:%d\n", bindTo, port);
    return 1;
  }
  std::printf("ironvow-server listening on %s:%d\n", bindTo, port);
  std::fflush(stdout);

  int nextId = 1;
  for (;;) {
    std::vector<pollfd> p = {{ls, POLLIN, 0}};
    std::vector<int> ids = {0};
    for (auto& c : clients) {
      p.push_back({c.second.fd, (short)(POLLIN | (c.second.out.empty() ? 0 : POLLOUT)), 0});
      ids.push_back(c.first);
    }
    poll(p.data(), p.size(), 1000);
    if (p[0].revents & POLLIN) {
      int fd = accept4(ls, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC);
      if (fd >= 0 && clients.size() >= MAX_CLIENTS) close(fd);
      else if (fd >= 0) {
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
        Client& c = clients[nextId++];
        c.fd = fd; c.seen = now();
      }
    }
    for (size_t i = 1; i < p.size(); i++) {
      Client& c = clients[ids[i]];
      if (p[i].revents & (POLLIN | POLLHUP | POLLERR)) receive(ids[i], c);
      if (!c.out.empty()) flush(c);
    }
    deliver();
    double t = now();
    for (auto it = clients.begin(); it != clients.end();) {
      Client& c = it->second;
      if (t - c.seen > (c.ws ? IDLE_TIMEOUT : HTTP_TIMEOUT)) { c.closing = true; c.out.clear(); }
      if (!c.closing) { ++it; continue; }
      flush(c);
      close(c.fd);
      hub.gone(it->first);
      it = clients.erase(it);
    }
    deliver();
  }
}
