// Stage foreground geometry: main stone slab, floating platforms and themed decor.
#include <cmath>
#include "../gfx/draw.h"
#include "stage_render.h"

namespace {
void underside(const StageFx& st, const Plat& g) {
  const StageDef& sd = *st.sd;
  int n = (int)st.rocks.size() - 1;
  float bottom = g.y + g.h;
  Col top = shade(hex(sd.stone), -0.55f), rock = hex(sd.rock);
  for (int i = 0; i < n; i++) {
    float k0 = (float)i / n, k1 = (float)(i + 1) / n;
    float x0 = lerpf(g.x + 10, g.x + g.w - 10, k0), x1 = lerpf(g.x + 10, g.x + g.w - 10, k1);
    float d0 = std::sin(k0 * PI) * 360 * (0.7f + st.rocks[i] * 0.5f);
    float d1 = std::sin(k1 * PI) * 360 * (0.7f + st.rocks[i + 1] * 0.5f);
    D::quad({x0, bottom}, {x1, bottom}, {x1, bottom + d1}, {x0, bottom + d0},
            top, top, mix(top, rock, d1 / 420), mix(top, rock, d0 / 420));
  }
}

void banner(const Plat& g, float bx, int t) {
  float sw = std::sin(t * 0.04f + bx) * 3;
  Col gold = hex(0xe2b85a);
  Path p;
  p.move(bx - 30, g.y + 6).line(bx + 30, g.y + 6).line(bx + 30 + sw, g.y + 120).line(bx + sw, g.y + 100).line(bx - 30 + sw, g.y + 120);
  D::stroke(p, 3, gold, true);
  D::fill(p, Paint(hex(0x7a1622)));
  float cx = bx + sw * 0.5f;
  D::quad({cx, g.y + 30}, {cx + 12, g.y + 50}, {cx, g.y + 70}, {cx - 12, g.y + 50}, gold, gold, gold, gold);
}

void slab(const StageFx& st, const Plat& g, int t) {
  const StageDef& sd = *st.sd;
  Col stone = hex(sd.stone);
  D::rectV(g.x, g.y, g.w, g.h, shade(stone, 0.12f), shade(stone, -0.45f));
  Col mortar = withA(BLACK, 0.28f);
  int row = 0;
  for (float y = g.y + 14; y < g.y + g.h; y += 22, row++) {
    D::line(g.x, y, g.x + g.w, y, 2, mortar, false);
    float yb = std::fmin(y + 22, g.y + g.h);
    for (float x = g.x + (row % 2) * 32; x < g.x + g.w; x += 64) D::line(x, y, x, yb, 2, mortar, false);
  }
  D::rectStroke(g.x, g.y, g.w, g.h, 3, withA(BLACK, 0.6f));
  D::rect(g.x - 4, g.y - 3, g.w + 8, 10, hex(sd.top));
  D::rect(g.x - 4, g.y - 3, g.w + 8, 2, withA(WHITE, 0.35f));
  if (sd.theme == Theme::Frost) {
    Col snow = hex(0xf4f9ff);
    for (float x = g.x; x < g.x + g.w; x += 46) {
      Path p; p.ellipse(x + 23, g.y + 4, 26, 7, 0, 0, PI, 10);
      D::fill(p, Paint(snow));
    }
    Col ice = rgb255(200, 230, 255, 0.85f);
    for (float x = g.x + 20; x < g.x + g.w; x += 37) {
      float l = 10 + std::fmod(x * 7, 22.f);
      if (l < 0) l += 22;
      D::tri({x - 4, g.y + g.h}, {x + 4, g.y + g.h}, {x, g.y + g.h + l}, ice, ice, ice);
    }
  } else if (sd.theme == Theme::Temple) {
    Col grass = hex(0x3f7a2a);
    for (float x = g.x; x < g.x + g.w; x += 9) {
      float l = 4 + std::fabs(std::fmod(x * 13, 9.f));
      D::rect(x, g.y - 3 - l * 0.4f, 3, l * 0.4f + 2, grass);
    }
    for (float x = g.x + 40; x < g.x + g.w; x += 120) {
      float l = 30 + std::fabs(std::fmod(x * 3, 50.f)) + std::sin(t * 0.03f + x) * 4;
      Path v; v.move(x, g.y + 4).quad(x + 8, g.y + l / 2, x - 2, g.y + l, 8);
      D::stroke(v, 3, rgb255(70, 140, 50, 0.9f));
    }
  } else {
    banner(g, -300, t);
    banner(g, 300, t);
  }
}

void torch(float x, float y, int t) {
  D::rect(x - 4, y - 60, 8, 60, hex(0x2b1d16));
  D::rect(x - 9, y - 66, 18, 8, hex(0x4a3428));
  float fl = std::sin(t * 0.3f + x) * 3 + std::sin(t * 0.71f) * 2;
  D::save();
  D::additive(true);
  D::radial(x, y - 80, 150 + fl * 4, rgb255(255, 170, 70, 0.45f), rgb255(255, 120, 40, 0));
  Path outer;
  outer.move(x - 9, y - 66).quad(x - 10 + fl, y - 86, x + fl, y - 104 - fl).quad(x + 10, y - 84, x + 9, y - 66);
  D::fill(outer, Paint(rgb255(255, 140, 40, 0.9f)));
  Path inner;
  inner.move(x - 4, y - 66).quad(x, y - 80, x + fl * 0.5f, y - 88).quad(x + 5, y - 76, x + 4, y - 66);
  D::fill(inner, Paint(rgb255(255, 240, 180, 0.9f)));
  D::restore();
}

void softPlat(const StageDef& sd, const Plat& p, int t) {
  float y = p.y, h = 16;
  if (sd.theme == Theme::Keep) {
    for (float cx : {p.x + 18, p.x + p.w - 18}) D::line(cx, y, cx, y - 900, 3, rgb255(40, 30, 30, 0.8f), false);
    D::rect(p.x, y, p.w, h, hex(0x6b4a31));
    D::rect(p.x, y, p.w, 4, hex(0x8a6343));
    for (float x = p.x + 40; x < p.x + p.w; x += 40) D::line(x, y, x, y + h, 2, withA(BLACK, 0.45f), false);
    D::rectStroke(p.x, y, p.w, h, 2, withA(BLACK, 0.45f));
  } else if (sd.theme == Theme::Frost) {
    D::roundRect(p.x, y, p.w, h + 6, 6, Paint::linear({0, y}, {0, y + h + 10}, rgb255(230, 248, 255, 0.95f), rgb255(120, 180, 230, 0.7f)));
    D::roundRectStroke(p.x, y, p.w, h + 6, 6, 2, withA(WHITE, 0.8f));
    Col ice = rgb255(180, 220, 255, 0.8f);
    for (float x = p.x + 14; x < p.x + p.w - 8; x += 26) {
      float l = 10 + std::fabs(std::fmod(x * 5, 18.f));
      D::tri({x - 4, y + h + 5}, {x + 4, y + h + 5}, {x, y + h + 5 + l}, ice, ice, ice);
    }
  } else {
    float bob = std::sin(t * 0.03f + p.x) * 2;
    Col s = hex(0x4c5a43);
    D::quad({p.x, y}, {p.x + p.w, y}, {p.x + p.w - 30, y + h + 26}, {p.x + 30, y + h + 26}, s, s, s, s);
    D::rect(p.x - 2, y - 2, p.w + 4, 6, hex(0x5f9a3a));
    D::save(); D::additive(true);
    Col rune = rgb255(150, 255, 190, 0.5f + 0.3f * std::sin(t * 0.05f + p.x));
    for (float x = p.x + 30; x < p.x + p.w - 30; x += 28) D::rect(x, y + 12, 10, 3, rune);
    D::restore();
    D::circle(p.x + p.w * 0.5f, y + h + 46 + bob, 9, hex(0x3a4634));
  }
}
}  // namespace

namespace SR {
void drawPlatforms(const StageFx& st, const Stage& stage, int t) {
  const StageDef& sd = *st.sd;
  const Plat& g = stage.ground;
  underside(st, g);
  for (const Plat& p : stage.plats) if (p.soft) softPlat(sd, p, t);
  slab(st, g, t);
  if (sd.theme == Theme::Keep) { torch(g.x + 40, g.y, t); torch(g.x + g.w - 40, g.y, t); }
}
}  // namespace SR
