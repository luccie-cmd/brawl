// RGBA float color + helpers mirroring the old canvas palette utilities.
#pragma once
#include "mathx.h"

struct Col {
  float r = 1, g = 1, b = 1, a = 1;
};

inline Col hex(uint32_t h, float a = 1.f) {
  return {((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f, a};
}
inline Col rgb255(float r, float g, float b, float a = 1.f) { return {r / 255.f, g / 255.f, b / 255.f, a}; }
inline Col withA(Col c, float a) { c.a = a; return c; }
inline Col mulA(Col c, float k) { c.a *= k; return c; }
inline Col mix(Col a, Col b, float t) {
  return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)};
}
// amt in [-1, 1]: negative darkens, positive lightens (alpha untouched).
inline Col shade(Col c, float amt) {
  auto f = [amt](float v) { return clampf(amt < 0 ? v * (1 + amt) : v + (1 - v) * amt, 0, 1); };
  return {f(c.r), f(c.g), f(c.b), c.a};
}

const Col WHITE{1, 1, 1, 1};
const Col BLACK{0, 0, 0, 1};
const Col OUTLINE{12 / 255.f, 9 / 255.f, 16 / 255.f, 0.92f};
