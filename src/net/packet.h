// Wire protocol: packet types, little-endian byte writer/reader, compact inputs.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "../game/types.h"

namespace Pkt {
constexpr uint32_t MAGIC = 0x564E5249;  // "IRNV"
constexpr uint8_t VERSION = 2;  // bump whenever gameplay rules change (online peers must match)
enum Type : uint8_t { HELLO = 1, WELCOME, REJECT, LOBBY, START, INPUT, SNAP, BYE, PUNCH };
enum Reject : uint8_t { R_VERSION = 1, R_FULL = 2 };
}  // namespace Pkt

struct Writer {
  std::vector<uint8_t> b;
  template <class T> void put(T v) {
    uint8_t tmp[sizeof(T)];
    std::memcpy(tmp, &v, sizeof(T));
    b.insert(b.end(), tmp, tmp + sizeof(T));
  }
  void bytes(const void* p, size_t n) { b.insert(b.end(), (const uint8_t*)p, (const uint8_t*)p + n); }
};

struct Reader {
  const uint8_t* p;
  size_t n, i = 0;
  bool ok = true;
  Reader(const uint8_t* d, size_t len) : p(d), n(len) {}
  template <class T> T get() {
    T v{};
    if (i + sizeof(T) > n) { ok = false; return v; }
    std::memcpy(&v, p + i, sizeof(T));
    i += sizeof(T);
    return v;
  }
  bool bytes(void* out, size_t len) {
    if (i + len > n) { ok = false; return false; }
    std::memcpy(out, p + i, len);
    i += len;
    return true;
  }
};

// One frame of player input, 4 bytes on the wire.
struct NetInput {
  int8_t mx = 0, my = 0;
  uint8_t bits = 0;
  int8_t stance = -1;
  enum { JUMP = 1, LIGHT = 2, HEAVY = 4, DODGE = 8, GB = 16, DOWNP = 32, GUARD = 64 };
  static constexpr uint8_t EDGES = JUMP | LIGHT | HEAVY | DODGE | GB | DOWNP;
  bool operator==(const NetInput& o) const { return mx == o.mx && my == o.my && bits == o.bits && stance == o.stance; }
  bool operator!=(const NetInput& o) const { return !(*this == o); }

  static NetInput pack(const Intent& in) {
    NetInput n;
    auto q = [](float v) { return (int8_t)std::lround(v < -1 ? -100 : v > 1 ? 100 : v * 100); };
    n.mx = q(in.mx); n.my = q(in.my);
    n.bits = (in.jump ? JUMP : 0) | (in.light ? LIGHT : 0) | (in.heavy ? HEAVY : 0) | (in.dodge ? DODGE : 0) |
             (in.gb ? GB : 0) | (in.downP ? DOWNP : 0) | (in.guard ? GUARD : 0);
    n.stance = (int8_t)in.stance;
    return n;
  }
  Intent unpack() const {
    Intent in;
    in.mx = mx / 100.f; in.my = my / 100.f;
    in.jump = bits & JUMP; in.light = bits & LIGHT; in.heavy = bits & HEAVY; in.dodge = bits & DODGE;
    in.gb = bits & GB; in.downP = bits & DOWNP; in.guard = bits & GUARD;
    in.stance = stance;
    return in;
  }
  NetInput held() const { NetInput n = *this; n.bits &= (uint8_t)~EDGES; return n; }  // for prediction
};
