#include "streams.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../net/stream_proto.h"
#include "handshake.h"

namespace {
bool starts(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }

std::string param(const std::string& query, const char* name) {
  std::string key = std::string(name) + "=";
  size_t i = 0;
  while (i < query.size()) {
    size_t end = query.find('&', i);
    if (end == std::string::npos) end = query.size();
    if (query.compare(i, key.size(), key) == 0) return query.substr(i + key.size(), end - i - key.size());
    i = end + 1;
  }
  return "";
}
}  // namespace

namespace Streams {
bool isStream(const std::string& r) {
  std::string p = std::string("GET ") + StreamProto::STREAM_PATH;
  return starts(r, p + " ") || starts(r, p + "?");
}
bool isPost(const std::string& r) { return starts(r, std::string("POST ") + StreamProto::POST_PATH + "?"); }

Post parsePost(const std::string& r) {
  Post p;
  size_t q = r.find('?'), sp = r.find(' ', q == std::string::npos ? 0 : q);
  if (q == std::string::npos || sp == std::string::npos) return p;
  std::string query = r.substr(q + 1, sp - q - 1), n = param(query, "n"), len = Http::header(r, "Content-Length");
  p.token = param(query, "t");
  if (p.token.empty() || p.token.size() > 64 || n.empty() || n.size() > 9 || len.empty() || len.size() > 9) return p;
  for (char c : n + len) if (c < '0' || c > '9') return p;
  p.seq = (uint32_t)std::strtoul(n.c_str(), nullptr, 10);
  p.length = (size_t)std::strtoul(len.c_str(), nullptr, 10);
  p.ok = p.length <= StreamProto::MAX_BODY;
  return p;
}

std::string newToken(std::mt19937_64& rng) {
  static const char* HEX = "0123456789abcdef";
  std::string t;
  for (int i = 0; i < 2; i++) {
    uint64_t v = rng();
    for (int k = 0; k < 16; k++) t += HEX[v >> (k * 4) & 15];
  }
  return t;
}

std::string head() {
  return "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nCache-Control: no-store, no-transform\r\n"
         "X-Accel-Buffering: no\r\nTransfer-Encoding: chunked\r\n\r\n";
}

std::string chunk(const std::string& d) {
  char size[16];
  std::snprintf(size, sizeof size, "%zx\r\n", d.size());
  return size + d + "\r\n";
}

std::string reply(int code) {
  const char* text = code == 204 ? "No Content" : code == 404 ? "Not Found" : "Bad Request";
  return "HTTP/1.1 " + std::to_string(code) + " " + text + "\r\nContent-Length: 0\r\nCache-Control: no-store\r\n"
         "Connection: close\r\n\r\n";
}
}  // namespace Streams
