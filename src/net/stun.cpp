#include "stun.h"
#include <algorithm>
#include <cstring>
#include <random>

namespace {
uint16_t be16(const uint8_t* p) { return (uint16_t)(p[0] << 8 | p[1]); }
uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
}  // namespace

namespace Stun {
const std::vector<const char*>& servers() {
  static const std::vector<const char*> s = {"stun.l.google.com:19302", "stun1.l.google.com:19302",
                                             "stun.cloudflare.com:3478"};
  return s;
}

void newTxid(uint8_t txid[12]) {
  static std::mt19937 rng(std::random_device{}());
  for (int i = 0; i < 12; i++) txid[i] = (uint8_t)rng();
}

std::vector<uint8_t> request(const uint8_t txid[12]) {
  std::vector<uint8_t> m = {0x00, 0x01, 0x00, 0x00, 0x21, 0x12, 0xA4, 0x42};  // Binding request, no attributes
  m.insert(m.end(), txid, txid + 12);
  return m;
}

bool isStun(const uint8_t* d, int n) { return n >= 20 && (d[0] & 0xC0) == 0 && be32(d + 4) == COOKIE; }

bool parse(const uint8_t* d, int n, const uint8_t txid[12], Addr& mapped) {
  if (!isStun(d, n) || be16(d) != 0x0101 || std::memcmp(d + 8, txid, 12) != 0) return false;
  int len = be16(d + 2), i = 20, end = std::min(n, 20 + len);
  bool found = false;
  while (i + 4 <= end) {
    uint16_t type = be16(d + i), alen = be16(d + i + 2);
    const uint8_t* v = d + i + 4;
    if (i + 4 + alen > end) break;
    if ((type == 0x0020 || type == 0x0001) && alen >= 8 && v[1] == 0x01) {  // (XOR-)MAPPED-ADDRESS, IPv4
      uint16_t port = be16(v + 2);
      uint32_t ip = be32(v + 4);
      if (type == 0x0020) { port ^= (uint16_t)(COOKIE >> 16); ip ^= COOKIE; }
      mapped.port = port;
      uint8_t b[4] = {(uint8_t)(ip >> 24), (uint8_t)(ip >> 16), (uint8_t)(ip >> 8), (uint8_t)ip};
      std::memcpy(&mapped.ip, b, 4);  // to network byte order
      found = true;
      if (type == 0x0020) break;  // prefer XOR-MAPPED
    }
    i += 4 + ((alen + 3) & ~3);
  }
  return found;
}
}  // namespace Stun
