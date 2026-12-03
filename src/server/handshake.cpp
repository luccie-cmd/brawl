#include "handshake.h"
#include <cctype>
#include <cstdint>
#include <cstring>

namespace {
uint32_t rol(uint32_t v, int n) { return v << n | v >> (32 - n); }

// SHA-1 is what RFC 6455 requires for the handshake; it isn't used for security.
void sha1(std::string m, uint8_t out[20]) {
  uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
  uint64_t bits = m.size() * 8;
  m += (char)0x80;
  while (m.size() % 64 != 56) m += '\0';
  for (int i = 7; i >= 0; i--) m += (char)(bits >> (i * 8));
  for (size_t o = 0; o < m.size(); o += 64) {
    uint32_t w[80];
    for (int i = 0; i < 16; i++) {
      const uint8_t* p = (const uint8_t*)m.data() + o + i * 4;
      w[i] = (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
    }
    for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    for (int i = 0; i < 80; i++) {
      uint32_t f, k;
      if (i < 20) { f = (b & c) | (~b & d); k = 0x5A827999; }
      else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
      else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
      else { f = b ^ c ^ d; k = 0xCA62C1D6; }
      uint32_t t = rol(a, 5) + f + e + k + w[i];
      e = d; d = c; c = rol(b, 30); b = a; a = t;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
  }
  for (int i = 0; i < 20; i++) out[i] = (uint8_t)(h[i / 4] >> (24 - i % 4 * 8));
}

bool same(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); i++) if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
  return true;
}
}  // namespace

namespace Http {
std::string header(const std::string& req, const std::string& name) {
  size_t i = req.find("\r\n");
  while (i != std::string::npos) {
    i += 2;
    size_t end = req.find("\r\n", i), colon = req.find(':', i);
    if (end == std::string::npos || end == i) break;
    if (colon < end && same(req.substr(i, colon - i), name)) {
      size_t v = colon + 1;
      while (v < end && req[v] == ' ') v++;
      return req.substr(v, end - v);
    }
    i = end;
  }
  return "";
}

std::string acceptKey(const std::string& key) {
  static const char* B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  uint8_t d[21] = {};
  sha1(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11", d);
  std::string out;
  for (int i = 0; i < 21; i += 3) {
    uint32_t v = (uint32_t)d[i] << 16 | (uint32_t)d[i + 1] << 8 | d[i + 2];
    for (int s = 18; s >= 0; s -= 6) out += B64[v >> s & 63];
  }
  out.back() = '=';  // 20 bytes leave one padding character
  return out;
}

std::string upgradeReply(const std::string& key) {
  return "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " +
         acceptKey(key) + "\r\n\r\n";
}

std::string page(const std::string& body) {
  return "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n"
         "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}
}  // namespace Http
