#include "joincode.h"
#include <cctype>
#include <cstring>

namespace {
// Crockford base32: no I, L, O, U — easy to read aloud and type.
const char* ALPHA = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

int value(char c) {
  c = (char)std::toupper((unsigned char)c);
  if (c == 'O') c = '0';
  if (c == 'I' || c == 'L') c = '1';
  const char* p = std::strchr(ALPHA, c);
  return p && *p ? (int)(p - ALPHA) : -1;
}

void putAddr(uint8_t* b, const Addr& a) {
  std::memcpy(b, &a.ip, 4);
  b[4] = (uint8_t)(a.port >> 8);
  b[5] = (uint8_t)a.port;
}
Addr getAddr(const uint8_t* b) {
  Addr a;
  std::memcpy(&a.ip, b, 4);
  a.port = (uint16_t)(b[4] << 8 | b[5]);
  return a;
}
}  // namespace

namespace JoinCode {
std::string normalize(const std::string& text) {
  std::string s;
  for (char c : text) if (value(c) >= 0) s += ALPHA[value(c)];
  return s;
}

std::string encode(const PeerInfo& p) {
  uint8_t raw[13];
  putAddr(raw, p.pub);
  putAddr(raw + 6, p.local);
  uint8_t sum = 0x5A;
  for (int i = 0; i < 12; i++) sum = (uint8_t)(sum * 31 + raw[i]);
  raw[12] = sum;  // checksum catches typos
  std::string out;
  uint32_t acc = 0;
  int bits = 0;
  for (uint8_t byte : raw) {
    acc = (acc << 8) | byte;
    bits += 8;
    while (bits >= 5) { out += ALPHA[(acc >> (bits - 5)) & 31]; bits -= 5; }
  }
  if (bits) out += ALPHA[(acc << (5 - bits)) & 31];
  std::string grouped;  // 21 chars -> groups of 4 for readability
  for (size_t i = 0; i < out.size(); i++) grouped += (i && i % 4 == 0 ? "-" : "") + std::string(1, out[i]);
  return grouped;
}

bool decode(const std::string& text, PeerInfo& outInfo) {
  std::string s = normalize(text);
  if (s.size() != 21) return false;
  uint8_t raw[14] = {};
  uint32_t acc = 0;
  int bits = 0, n = 0;
  for (char c : s) {
    acc = (acc << 5) | (uint32_t)value(c);
    bits += 5;
    if (bits >= 8) { if (n < 14) raw[n++] = (uint8_t)(acc >> (bits - 8)); bits -= 8; }
  }
  if (n < 13) return false;
  uint8_t sum = 0x5A;
  for (int i = 0; i < 12; i++) sum = (uint8_t)(sum * 31 + raw[i]);
  if (sum != raw[12]) return false;
  outInfo.pub = getAddr(raw);
  outInfo.local = getAddr(raw + 6);
  return outInfo.pub.valid() || outInfo.local.valid();
}

uint64_t roomId(const std::string& a, const std::string& b) {
  std::string x = normalize(a), y = normalize(b);
  if (y < x) std::swap(x, y);
  uint64_t h = 1469598103934665603ull;
  for (char c : x + "|" + y) { h ^= (uint8_t)c; h *= 1099511628211ull; }
  return h;
}
}  // namespace JoinCode
