// WebSocket worker for Linux and Android: POSIX sockets + OpenSSL.
#ifndef _WIN32
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <openssl/ssl.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <csignal>
#include <random>
#include "ws_client.h"
#include "ws_frame.h"
#ifdef __ANDROID__
#include "../android/ca_store.h"
#endif

namespace {
constexpr int TIMEOUT_MS = 8000;

int dial(const WsUrl& u) {
  addrinfo hints{}, *res = nullptr;
  hints.ai_socktype = SOCK_STREAM;
  if (getaddrinfo(u.host.c_str(), std::to_string(u.port).c_str(), &hints, &res) != 0) return -1;
  int fd = -1;
  for (addrinfo* a = res; a && fd < 0; a = a->ai_next) {
    int s = socket(a->ai_family, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (s < 0) continue;
    int err = 0;
    socklen_t len = sizeof err;
    pollfd p{s, POLLOUT, 0};
    if ((connect(s, a->ai_addr, a->ai_addrlen) == 0 || errno == EINPROGRESS) && poll(&p, 1, 3000) == 1 &&
        getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && err == 0) fd = s;
    else ::close(s);
  }
  freeaddrinfo(res);
  int one = 1;
  if (fd >= 0) setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
  return fd;
}

// Non-blocking stream, TLS or plain. read/write return >0 bytes, 0 = try later, -1 = closed.
struct Stream {
  int fd = -1;
  SSL_CTX* ctx = nullptr;
  SSL* ssl = nullptr;
  short want = 0;  // extra poll event TLS is waiting for

  ~Stream() {
    if (ssl) SSL_free(ssl);
    if (ctx) SSL_CTX_free(ctx);
    if (fd >= 0) ::close(fd);
  }
  int result(int r) {
    if (r > 0) return r;
    int e = SSL_get_error(ssl, r);
    if (e == SSL_ERROR_WANT_READ) return 0;
    if (e == SSL_ERROR_WANT_WRITE) { want = POLLOUT; return 0; }
    return -1;
  }
  int plain(ssize_t r, bool reading) {
    if (r > 0) return (int)r;
    if (r == 0 && reading) return -1;
    return errno == EAGAIN || errno == EINTR ? 0 : -1;
  }
  int read(char* b, int n) { return ssl ? result(SSL_read(ssl, b, n)) : plain(::recv(fd, b, n, 0), true); }
  int write(const char* b, int n) { return ssl ? result(SSL_write(ssl, b, n)) : plain(::send(fd, b, n, MSG_NOSIGNAL), false); }
  bool wait(short ev) {
    pollfd p{fd, (short)(ev | want), 0};
    want = 0;
    return poll(&p, 1, TIMEOUT_MS) == 1;
  }
  bool connect(const WsUrl& u) {
    fd = dial(u);
    if (fd < 0) return false;
    if (!u.secure) return true;
    ctx = SSL_CTX_new(TLS_client_method());
#ifdef __ANDROID__
    if (!ctx || !AndroidCa::load(ctx)) return false;
#else
    if (!ctx || !SSL_CTX_set_default_verify_paths(ctx)) return false;
#endif
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);
    SSL_CTX_set_mode(ctx, SSL_MODE_ENABLE_PARTIAL_WRITE | SSL_MODE_ACCEPT_MOVING_WRITE_BUFFER);
    ssl = SSL_new(ctx);
    if (!ssl || !SSL_set_tlsext_host_name(ssl, u.host.c_str()) || !SSL_set1_host(ssl, u.host.c_str())) return false;
    SSL_set_fd(ssl, fd);
    for (;;) {
      int r = result(SSL_connect(ssl));
      if (r) return r > 0;
      if (!wait(POLLIN)) return false;
    }
  }
};

bool upgrade(Stream& s, const WsUrl& u, std::string& rest) {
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

void pump(WsLink& l, Stream& s, std::string rest) {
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
    Stream s;
    std::string rest;
    if (s.connect(url) && upgrade(s, url, rest)) {
      l->state = WsLink::Open;
      pump(*l, s, rest);
    }
  }
  l->state = WsLink::Closed;
}
}  // namespace WsImpl
#endif
