// Non-blocking TCP stream for Linux / Android, optionally over TLS (OpenSSL), used
// by the WebSocket and HTTP/2 clients. read / write return >0 bytes, 0 = try later,
// -1 = closed.
#pragma once
#ifndef _WIN32
#include <openssl/ssl.h>
#include <string>
#include "ws_client.h"

constexpr int NET_TIMEOUT_MS = 8000;

struct TlsStream {
  int fd = -1;
  SSL_CTX* ctx = nullptr;
  SSL* ssl = nullptr;
  short want = 0;  // extra poll event TLS is waiting for

  TlsStream() = default;
  TlsStream(const TlsStream&) = delete;
  TlsStream& operator=(const TlsStream&) = delete;
  ~TlsStream();
  // alpn: wire-format protocol list to offer (e.g. "\x02h2"), or empty for none.
  bool connect(const WsUrl& u, const std::string& alpn = "");
  std::string protocol() const;  // protocol the server picked through ALPN, "" if none
  int read(char* b, int n);
  int write(const char* b, int n);
  bool wait(short ev);
};
#endif
