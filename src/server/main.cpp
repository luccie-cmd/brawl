// ironvow-server: matchmaking + relay over WebSockets or the HTTP streaming
// transport (net/stream_proto.h), meant to sit behind a Cloudflare tunnel (which
// adds TLS and HTTP/2).  Usage: ironvow-server [port] [bind address]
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
#include "../net/stream_proto.h"
#include "../net/ws_frame.h"
#include "handshake.h"
#include "hub.h"
#include "streams.h"

namespace {
constexpr size_t MAX_CLIENTS = 400, MAX_PER_IP = 10, RELAY_BACKLOG = 4096, MAX_BACKLOG = 65536;
constexpr double HTTP_TIMEOUT = 10, IDLE_TIMEOUT = 70, STREAM_KEEPALIVE = 15;

struct Client {
  int fd = -1;
  bool ws = false, sse = false, closing = false;  // WebSocket / event stream (else plain HTTP)
  double seen = 0, sent = 0;
  std::string ip, out, token;
  Ws::Decoder in;
  uint32_t nextSeq = 0;                     // event stream: next POST to apply
  std::map<uint32_t, std::string> pending;  // POSTs that arrived early
};

double now() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

std::map<int, Client> clients;
std::map<std::string, int> tokens;  // event-stream session token -> client id
Hub hub;
std::mt19937_64 tokenRng{std::random_device{}()};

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
    if (c.sse) { c.out += Streams::chunk(StreamProto::event(o.msg.data(), o.msg.size())); c.sent = now(); }
    else Ws::encode(c.out, Ws::BINARY, o.msg.data(), o.msg.size(), 0);
    if (c.out.size() > MAX_BACKLOG) c.closing = true;
    flush(c);
  }
  hub.outbox.clear();
}

bool allowIp(Client& c, const std::string& req) {
  c.ip = Http::header(req, "CF-Connecting-IP");
  size_t sameIp = 0;
  for (const auto& o : clients) sameIp += !c.ip.empty() && o.second.ip == c.ip;
  return sameIp <= MAX_PER_IP;
}

// Client messages from one POST, applied in the order the client sent the POSTs.
void post(Client& c, const Streams::Post& p, const std::string& body) {
  auto it = tokens.find(p.token);
  if (it == tokens.end() || clients[it->second].closing) { c.out += Streams::reply(404); c.closing = true; return; }
  int sid = it->second;
  Client& s = clients[sid];
  s.seen = now();
  if (p.seq >= s.nextSeq && p.seq < s.nextSeq + 256) s.pending[p.seq] = body;
  for (auto q = s.pending.find(s.nextSeq); q != s.pending.end() && !s.closing; q = s.pending.find(++s.nextSeq)) {
    std::vector<Hub::Bytes> msgs;
    if (!StreamProto::unpack(q->second, msgs)) s.closing = true;
    for (const Hub::Bytes& m : msgs) if (!s.closing && !hub.message(sid, m)) s.closing = true;
    s.pending.erase(q);
  }
  c.out += Streams::reply(204);
  c.closing = true;
}

void http(int id, Client& c) {
  std::string& b = c.in.buf;
  size_t end = b.find("\r\n\r\n");
  if (end == std::string::npos) { if (b.size() > 8192) c.closing = true; return; }
  std::string req = b.substr(0, end + 4), key = Http::header(req, "Sec-WebSocket-Key");
  if (Streams::isPost(req)) {
    Streams::Post p = Streams::parsePost(req);
    if (!p.ok) { c.out += Streams::reply(400); c.closing = true; return; }
    if (b.size() < end + 4 + p.length) return;  // body still arriving
    post(c, p, b.substr(end + 4, p.length));
    b.clear();
    return;
  }
  b.erase(0, end + 4);
  if (Streams::isStream(req)) {
    if (!allowIp(c, req)) { c.closing = true; return; }
    c.sse = true;
    c.token = Streams::newToken(tokenRng);
    tokens[c.token] = id;
    c.out += Streams::head() + Streams::chunk("data: !" + c.token + "\n\n");
    c.sent = now();
    return;
  }
  if (key.empty() || key.size() > 64) {
    c.out += Http::page("Ironvow matchmaking server is online.\nMatches in progress: " + std::to_string(hub.matches()) + "\n");
    c.closing = true;
    return;
  }
  if (!allowIp(c, req)) { c.closing = true; return; }
  c.out += Http::upgradeReply(key);
  c.ws = true;
}

void receive(int id, Client& c) {
  char b[8192];
  ssize_t n = recv(c.fd, b, sizeof b, 0);
  if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) { c.closing = true; c.out.clear(); return; }
  if (n < 0) return;
  if (c.sse) return;  // nothing more is expected on an event stream
  c.in.buf.append(b, (size_t)n);
  if (!c.ws) http(id, c);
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
      if (t - c.seen > (c.ws || c.sse ? IDLE_TIMEOUT : HTTP_TIMEOUT)) { c.closing = true; c.out.clear(); }
      if (c.sse && !c.closing && t - c.sent > STREAM_KEEPALIVE) { c.out += Streams::chunk(":\n\n"); c.sent = t; flush(c); }
      if (!c.closing) { ++it; continue; }
      if (!c.token.empty()) tokens.erase(c.token);
      flush(c);
      close(c.fd);
      hub.gone(it->first);
      it = clients.erase(it);
    }
    deliver();
  }
}
