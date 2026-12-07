#include "pose.h"
#include <algorithm>
#include <cmath>

namespace {
WPose mixW(const WPose& a, const WPose& b, float t) {
  return {lerpf(a.gx, b.gx, t), lerpf(a.gy, b.gy, t), lerpf(a.ang, b.ang, t), lerpf(a.phi, b.phi, t)};
}
WPose relax(float h) { return {14, -h * 0.5f, 0.95f, 0}; }
WPose ready(float h) { return {20, -h * 0.63f, -0.32f, 0}; }
WPose guardKey(int dir, float h) {
  if (dir == HIGH) return {8, -h * 0.84f, -1.3f, 0};
  if (dir == LOW) return {16, -h * 0.47f, 0.6f, 0};
  return ready(h);
}
// B = windup peak, C = end of the active swing.
WPose keyB(int dir, float h) {
  switch (dir) {
    case HIGH: return {-6, -h * 1.0f, -2.55f, 0};
    case MID: return {-16, -h * 0.66f, -0.12f, 2.85f};
    case DOWN: return {10, -h * 0.95f, -0.9f, 0};
    case RISE: return {14, -h * 0.35f, 1.2f, 0};
    default: return {-10, -h * 0.36f, 2.45f, 0};
  }
}
WPose keyC(int dir, float h) {
  switch (dir) {
    case HIGH: return {26, -h * 0.5f, 0.75f, 0};
    case MID: return {30, -h * 0.6f, 0.05f, -0.45f};
    case DOWN: return {16, -h * 0.4f, 1.5f, 0};
    case RISE: return {14, -h * 1.05f, -1.65f, 0};
    default: return {28, -h * 0.66f, -0.95f, 0};
  }
}

WPose attackPose(Fighter& f, const WPose& base, Pose& P) {
  const Move& m = f.move();
  float h = f.h();
  int t = f.t, rec = f.recoveryOf(m);
  WPose B = keyB(m.pose, h), C = keyC(m.pose, h);
  bool sig = f.atk.slot >= NSIGN;
  if (sig) B.gx -= 6;
  if (t < f.startup()) {
    float k = easeOut((float)t / f.startup());
    P.lean = -0.14f * k * (sig ? 1.6f : 1.f);
    if (f.atk.charge) P.lean += std::sin(f.anim.t * 1.4f) * 0.03f;
    return mixW(f.anim.hasAtkFrom ? f.anim.atkFrom : base, B, k);
  }
  int swing = std::min(m.active, 8);
  if (t < f.startup() + m.active) {
    P.lean = 0.2f;
    if (f.atk.slot == NAIR) P.rot = TAU * 0.5f * (t - f.startup()) / m.active - 0.6f;
    return mixW(B, C, easeOut(std::fmin(1.f, (float)(t - f.startup() + 1) / swing)));
  }
  float k = std::fmin(1.f, (float)(t - f.startup() - m.active) / rec);
  P.lean = 0.2f * (1 - k);
  return mixW(C, base, easeInOut(k));
}

void setFeet(Pose& P, float a0, float a1, float b0, float b1) {
  P.feet[0][0] = a0; P.feet[0][1] = a1; P.feet[1][0] = b0; P.feet[1][1] = b1;
}

void feet(Fighter& f, Pose& P) {
  St st = f.state;
  float run = f.anim.run;
  if (P.tuck) return setFeet(P, -8, -34, 8, -30);
  if (!f.onGround) {
    if (st == St::Hitstun) return setFeet(P, -18, -10, 20, -6);
    bool up = f.vy < 0;
    return setFeet(P, -12, up ? -18.f : -8.f, 14, up ? -28.f : -14.f);
  }
  if (st == St::Attack && f.hasAtk && f.t >= f.startup()) return setFeet(P, -24, 0, 26, 0);
  if (std::fabs(f.vx) > 0.6f && st == St::Normal) {
    float s = clampf(std::fabs(f.vx) / f.def->speed(), 0.25f, 1), amp = 24.f;
    P.hipY -= std::fabs(std::cos(run)) * 3 * s;
    P.lean += (f.dashT > 0 ? 0.45f : 0.12f) * s * signf(f.vx * f.facing);
    return setFeet(P, std::sin(run) * amp * s - 2, -std::fmax(0.f, std::cos(run)) * 14 * s,
                   std::sin(run + PI) * amp * s + 4, -std::fmax(0.f, std::cos(run + PI)) * 14 * s);
  }
  setFeet(P, -14, 0, 16, 0);
}
}  // namespace

namespace PoseSys {
Pose compute(Fighter& f) {
  float h = f.h();
  Anim& A = f.anim;
  St st = f.state;
  int t = f.t;
  Pose P;
  P.hipY = -h * 0.48f;
  WPose base = f.guard || st == St::Blockstun ? guardKey(f.stance, h) : mixW(relax(h), ready(h), 0.8f);
  WPose w = base;
  float smooth = 0.3f;

  if (st == St::Attack && f.hasAtk) { w = attackPose(f, base, P); smooth = 1; }
  else if (st == St::Hitstun) {
    P.lean = -0.35f; w = mixW(base, relax(h), 0.6f);
    if (f.stunKb > 13) P.rot = A.spin;
  } else if (st == St::Normal && f.wall && f.inp.mx * f.wall > 0.3f) {
    P.lean = -0.15f; w = {16, -h * 0.5f, 1.2f, 0};
  } else if (st == St::Stagger || st == St::Grabbed) {
    P.lean = -0.32f; w = {6, -h * 0.42f, 1.25f, 0};
  } else if (st == St::Flourish) {
    P.lean = 0.12f; w = {24, -h * 0.82f, -0.9f, 0}; smooth = 0.6f;
  } else if (st == St::Break || st == St::Grabbing) {
    P.lean = 0.3f; w = {h * 0.34f, -h * 0.6f, -1.5f, 0};
  } else if (st == St::Dodge) {
    const DodgeInfo& d = f.dodge;
    float k = (float)t / d.dur;
    P.alpha = 0.55f;
    if (!d.air) P.lean = -0.3f;
    else P.sx = 1 + 0.15f * std::sin(k * PI);
  }
  if (st == St::Normal && f.onGround) P.hipY += std::sin(A.t * 0.08f) * 1.2f;
  P.lean += std::sin(A.t * 0.06f) * 0.015f;

  feet(f, P);
  A.w = smooth >= 1 || !A.hasW ? w : mixW(A.w, w, smooth);
  A.hasW = true;
  P.w = A.w;
  return P;
}

// Upper-body local point -> world point (mirrors the renderer's transforms).
Vec2 toWorld(const Fighter& f, const Pose& P, Vec2 pt, bool upper) {
  float x = pt.x, y = pt.y;
  if (upper && P.lean != 0) {
    float c = std::cos(P.lean), s = std::sin(P.lean), dy = y - P.hipY;
    float nx = x * c - dy * s, ny = P.hipY + x * s + dy * c;
    x = nx; y = ny;
  }
  if (P.rot != 0) {
    float c = std::cos(P.rot), s = std::sin(P.rot), cy = -f.h() / 2, dy = y - cy;
    float nx = x * c - dy * s, ny = cy + x * s + dy * c;
    x = nx; y = ny;
  }
  return {f.x + f.facing * x, f.y + y};
}

Vec2 weaponPoint(const Fighter& f, const Pose& P, float dist) {
  const WPose& w = P.w;
  float cp = std::cos(w.phi);
  return toWorld(f, P, {w.gx + std::cos(w.ang) * cp * dist, w.gy + std::sin(w.ang) * cp * dist}, true);
}
}  // namespace PoseSys
