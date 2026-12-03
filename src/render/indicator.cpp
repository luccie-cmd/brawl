#include "indicator.h"
#include <cmath>
#include "../game/duel.h"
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

// Three arcs: your guard direction in team colour, an incoming attack in red
// (light) or orange (heavy), flashing while it can be parried.
void drawZones(const Fighter& f, float cx, float cy, int frame) {
  const float R = 23;
  bool atk = f.state == St::Attack && f.hasAtk && f.t < f.startup() + f.move().active;
  if (!atk && !f.guard && f.state != St::Break) return;
  D::circle(cx, cy, R + 9, withA(rgb255(8, 6, 12), 0.72f));
  if (f.state == St::Break) {
    Col p = hex(0xc779ff);
    D::quad({cx, cy - 11}, {cx + 9, cy}, {cx, cy + 11}, {cx - 9, cy}, p, p, p, p);
    return;
  }
  int zone = atk ? Duel::zoneOf(f.move()) : f.stance, left = f.startup() - f.t;
  Col c = !atk ? f.team : f.heavyAtk() ? hex(0xff8a1f) : hex(0xff3b3b);
  if (atk && left >= 0 && left <= Duel::parryWindow(f) && ((frame >> 1) & 1)) c = hex(0xfff3c0);
  for (int d = 0; d < 3; d++) arcSeg(cx, cy, R, d, f.facing, d == zone ? c : withA(WHITE, 0.3f), d == zone ? 11.f : 5.f, 1, d == zone ? 5.f : 0.f);
  if (atk && left > 0) arcSeg(cx, cy, R + 10, zone, f.facing, WHITE, 3, (float)f.t / f.startup());
}

void draw(const Fighter& f, int frame) {
  if (!f.anim.hasPose) return;
  float y = f.y - f.h() - 46;
  drawZones(f, f.x, y, frame);
  TextStyle ts;
  ts.px = 15; ts.col = f.team; ts.weight = 0.16f;
  ts.outline = withA(rgb255(8, 6, 12), 0.85f); ts.outlineW = 2;
  Txt::draw(f.tag, f.x, y - 42, ts);
}
}  // namespace Indicator
