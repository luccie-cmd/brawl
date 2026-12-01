#include "indicator.h"
#include <cmath>
#include "../gfx/draw.h"
#include "../gfx/font.h"

namespace {
const float SEG[3][2] = {{-115, -65}, {-25, 25}, {65, 115}};
float rad(float d) { return d * PI / 180.f; }

void arcSeg(float cx, float cy, float r, int dir, int facing, Col c, float lw, float frac = 1, float glow = 0) {
  float a0 = SEG[dir][0], a1 = SEG[dir][1];
  if (facing < 0) { float t = a0; a0 = 180 - a1; a1 = 180 - t; }
  float end = a0 + (a1 - a0) * frac;
  if (glow > 0) {
    D::save(); D::additive(true);
    D::arc(cx, cy, r, rad(a0), rad(end), lw + glow, withA(c, 0.25f * c.a));
    D::restore();
  }
  D::arc(cx, cy, r, rad(a0), rad(end), lw, c);
}
}  // namespace

namespace Indicator {
void drawShadow(const Fighter& f, const Stage& stage) {
  const Plat* best = nullptr;
  for (const Plat& p : stage.plats) {
    if (f.x < p.x - 10 || f.x > p.x + p.w + 10 || p.y < f.y - 1) continue;
    if (!best || p.y < best->y) best = &p;
  }
  if (!best) return;
  float dist = best->y - f.y, s = clampf(1 - dist / 420, 0.2f, 1);
  D::ellipse(f.x, best->y + 1, 34 * s, 8 * s, 0, withA(BLACK, 0.45f * s));
  D::save();
  D::additive(true);
  D::translate(f.x, best->y);
  D::scale(1, 10.f / 46.f);
  D::radial(0, 0, 46 * s, withA(f.team, 0.35f * s), withA(f.team, 0));
  D::restore();
}

void draw(const Fighter& f, int frame) {
  if (!f.anim.hasPose) return;
  float cx = f.x, cy = f.y - f.h() - 30, R = 17;
  D::circle(cx, cy, R + 6, withA(rgb255(8, 6, 12), 0.45f));

  const Attack& a = f.atk;
  bool attacking = f.state == St::Attack && f.hasAtk && f.t < a.windup + a.active;
  for (int dir = 0; dir < 3; dir++) {
    Col c = withA(WHITE, 0.16f);
    float lw = 4, glow = 0;
    if (dir == f.stance) {
      c = f.guard ? f.team : withA(f.team, 0.55f);
      lw = f.guard ? 6.f : 5.f; glow = f.guard ? 10.f : 0.f;
    }
    if (attacking && a.dir == dir) {
      int left = a.windup - f.t, win = a.heavy ? 13 : 9;
      c = a.heavy ? hex(0xff8a1f) : hex(0xff3b3b);
      lw = a.heavy ? 9.f : 7.f; glow = 16;
      if (left >= 0 && left <= win && ((frame >> 1) & 1)) c = hex(0xfff3c0);  // parry window flash
    }
    if (f.exhausted && !(attacking && a.dir == dir)) c = withA(rgb255(150, 150, 150), 0.3f);
    arcSeg(cx, cy, R, dir, f.facing, c, lw, 1, glow);
  }
  // Windup progress ring on the attacking arc.
  if (attacking && f.t < a.windup) {
    arcSeg(cx, cy, R + 8, a.dir, f.facing, withA(WHITE, 0.85f), 2, (float)f.t / a.windup);
  }
  // Guard break telegraph.
  if (f.state == St::GB && f.t < 10) {
    Col p = hex(0xc779ff);
    D::save(); D::additive(true); D::circle(cx, cy, 14, withA(p, 0.35f)); D::restore();
    D::quad({cx, cy - 9}, {cx + 7, cy}, {cx, cy + 9}, {cx - 7, cy}, p, p, p, p);
  } else {
    D::circle(cx, cy, 3, f.guard ? f.team : withA(WHITE, 0.35f));
  }
  TextStyle ts;
  ts.px = 15; ts.col = f.team; ts.weight = 0.16f;
  ts.outline = withA(rgb255(8, 6, 12), 0.85f); ts.outlineW = 2;
  Txt::draw(f.tag, cx, cy - R - 16, ts);
}
}  // namespace Indicator
