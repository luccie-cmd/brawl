// Server link for Linux and Android: POSIX sockets + OpenSSL. wss:// URLs use the
// HTTP/2 streaming transport (h2_link_posix.cpp) when the server offers HTTP/2,
// everything else a WebSocket.
#ifndef _WIN32
#include <poll.h>
#include <sys/eventfd.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <csignal>
#include <random>
#include "h2_link.h"
#include "tls_stream.h"
#include "ws_client.h"
#include "ws_frame.h"

namespace {
bool upgrade(TlsStream& s, const WsUrl& u, std::string& rest) {
  std::string req = "GET / HTTP/1.1\r\nHost: " + u.host + "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                    "Sec-WebSocket-Key: aXJvbnZvdy1icmF3bGVyIQ==\r\nSec-WebSocket-Version: 13\r\nUser-Agent: Ironvow\r\n\r\n";
  while (!req.empty()) {
    int n = s.write(req.data(), (int)req.size());
    if (n < 0 || (n == 0 && !s.wait(POLLOUT))) return false;
    req.erase(0, (size_t)n);
  }
  char b[2048];
  while (rest.find("\r\n\r\n") == std::string::npos) {
    int n = s.read(b, sizeof b);
    if (n < 0 || rest.size() > 16384 || (n == 0 && !s.wait(POLLIN))) return false;
    rest.append(b, (size_t)n);
  }
  bool ok = rest.compare(0, 12, "HTTP/1.1 101") == 0;
  rest.erase(0, rest.find("\r\n\r\n") + 4);
  return ok;
}

void pump(WsLink& l, TlsStream& s, std::string rest) {
  std::mt19937 rng(std::random_device{}());
  Ws::Decoder dec;
  dec.buf.swap(rest);
  std::string out;
  char b[4096];
  for (;;) {
    Ws::Decoder::Result r;
    while ((r = dec.next(false)) == Ws::Decoder::Message) {
      if (dec.op == Ws::CLOSE) return;
      if (dec.op == Ws::PING) Ws::encode(out, Ws::PONG, dec.msg.data(), dec.msg.size(), rng() | 1);
      if (dec.op != Ws::BINARY) continue;
      std::lock_guard<std::mutex> lk(l.mtx);
      l.in.push_back(dec.msg);
    }
    if (r == Ws::Decoder::Error) return;
    bool stopping = l.stop;
    if (out.empty()) {  // keep messages in the queue until the socket takes them
      std::lock_guard<std::mutex> lk(l.mtx);
      for (auto& m : l.out) Ws::encode(out, Ws::BINARY, m.data(), m.size(), rng() | 1);
      l.out.clear();
    }
    while (!out.empty()) {
      int n = s.write(out.data(), (int)out.size());
      if (n < 0) return;
      if (n == 0) break;
      out.erase(0, (size_t)n);
    }
    if (stopping) return;
    int n = s.read(b, sizeof b);
    if (n < 0) return;
    if (n > 0) { dec.buf.append(b, (size_t)n); continue; }
    pollfd p[2] = {{s.fd, (short)(POLLIN | s.want | (out.empty() ? 0 : POLLOUT)), 0}, {l.wakeFd, POLLIN, 0}};
    s.want = 0;
    poll(p, 2, 1000);
    uint64_t v;
    if (p[1].revents && ::read(l.wakeFd, &v, sizeof v) < 0) continue;
  }
}
}  // namespace

WsLink::~WsLink() { if (wakeFd >= 0) ::close(wakeFd); }

namespace WsImpl {
bool prepare(WsLink& l) {
  std::signal(SIGPIPE, SIG_IGN);  // OpenSSL writes without MSG_NOSIGNAL
  l.wakeFd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
  return l.wakeFd >= 0;
}
void wake(WsLink& l) {
  uint64_t one = 1;
  if (::write(l.wakeFd, &one, sizeof one) < 0) return;  // counter full: already awake
}
void run(std::shared_ptr<WsLink> l, WsUrl url) {
  {
    static const std::string ALPN("\x02" "h2" "\x08" "http/1.1", 12);
    TlsStream s;
    std::string rest;
    bool ok = s.connect(url, url.secure ? ALPN : std::string());
    if (ok && s.protocol() == "h2") {
      H2Link::run(*l, s, url);
    } else if (ok && upgrade(s, url, rest)) {
      l->state = WsLink::Open;
      pump(*l, s, rest);
    }
  }
  l->state = WsLink::Closed;
}
}  // namespace WsImpl
#endif
