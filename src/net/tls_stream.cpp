#ifndef _WIN32
#include "tls_stream.h"
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#ifdef __ANDROID__
#include "../android/ca_store.h"
#endif

namespace {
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

int plain(ssize_t r, bool reading) {
  if (r > 0) return (int)r;
  if (r == 0 && reading) return -1;
  return errno == EAGAIN || errno == EINTR ? 0 : -1;
}
}  // namespace

TlsStream::~TlsStream() {
  if (ssl) SSL_free(ssl);
  if (ctx) SSL_CTX_free(ctx);
  if (fd >= 0) ::close(fd);
}

static int tlsResult(SSL* ssl, short& want, int r) {
  if (r > 0) return r;
  int e = SSL_get_error(ssl, r);
  if (e == SSL_ERROR_WANT_READ) return 0;
  if (e == SSL_ERROR_WANT_WRITE) { want = POLLOUT; return 0; }
  return -1;
}

int TlsStream::read(char* b, int n) { return ssl ? tlsResult(ssl, want, SSL_read(ssl, b, n)) : plain(::recv(fd, b, n, 0), true); }
int TlsStream::write(const char* b, int n) {
  return ssl ? tlsResult(ssl, want, SSL_write(ssl, b, n)) : plain(::send(fd, b, n, MSG_NOSIGNAL), false);
}

bool TlsStream::wait(short ev) {
  pollfd p{fd, (short)(ev | want), 0};
  want = 0;
  return poll(&p, 1, NET_TIMEOUT_MS) == 1;
}

std::string TlsStream::protocol() const {
  const unsigned char* p = nullptr;
  unsigned n = 0;
  if (ssl) SSL_get0_alpn_selected(ssl, &p, &n);
  return p ? std::string((const char*)p, n) : std::string();
}

bool TlsStream::connect(const WsUrl& u, const std::string& alpn) {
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
  // SSL_CTX_set_alpn_protos returns 0 on success.
  if (!alpn.empty() && SSL_CTX_set_alpn_protos(ctx, (const unsigned char*)alpn.data(), (unsigned)alpn.size()) != 0) return false;
  ssl = SSL_new(ctx);
  if (!ssl || !SSL_set_tlsext_host_name(ssl, u.host.c_str()) || !SSL_set1_host(ssl, u.host.c_str())) return false;
  SSL_set_fd(ssl, fd);
  for (;;) {
    int r = tlsResult(ssl, want, SSL_connect(ssl));
    if (r) return r > 0;
    if (!wait(POLLIN)) return false;
  }
}
#endif
