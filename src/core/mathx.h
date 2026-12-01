// Small math toolkit: vectors, rects, easing, deterministic + global RNG.
#pragma once
#include <cmath>
#include <cstdint>

constexpr float PI = 3.14159265358979f;
constexpr float TAU = PI * 2.f;

struct Vec2 {
  float x = 0, y = 0;
  Vec2() = default;
  Vec2(float x_, float y_) : x(x_), y(y_) {}
  Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
  Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
  Vec2 operator*(float k) const { return {x * k, y * k}; }
};

struct Rect { float x = 0, y = 0, w = 0, h = 0; };

inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float signf(float v) { return v < 0 ? -1.f : v > 0 ? 1.f : 0.f; }
inline float approach(float v, float target, float step) {
  return v < target ? std::fmin(v + step, target) : std::fmax(v - step, target);
}
inline float easeOut(float t) { return 1 - (1 - t) * (1 - t); }
inline float easeInOut(float t) { return t < 0.5f ? 2 * t * t : 1 - std::pow(-2 * t + 2, 2.f) / 2; }
inline bool overlap(const Rect& a, const Rect& b) {
  return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

// xorshift32 — deterministic so procedural stage art is identical every run.
struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed = 1) : s(seed ? seed : 1) {}
  float next() {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (float)(s % 100000u) / 100000.f;
  }
};

float frand();  // global [0, 1)
inline float frand(float a, float b) { return a + frand() * (b - a); }
inline int irand(int n) { int v = (int)(frand() * n); return v >= n ? n - 1 : v; }
