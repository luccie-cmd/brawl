#include "weapons.h"
#include <cmath>
#include "../gfx/draw.h"

namespace {
Paint steel(float y0, float y1) {
  return Paint::linear3({0, y0}, {0, y1}, hex(0xf6f9fc), hex(0xc3ccd6), hex(0x5f6a78));
}
void shaft(float x0, float x1, float w, Col c) {
  D::line(x0, 0, x1, 0, w + 3, OUTLINE);
  D::line(x0, 0, x1, 0, w, c);
}
void band(float x, Col c) { D::line(x, -3, x, 3, 3, c, false); }

void sword(const CharDef& d) {
  const float L = 84;
  Col trim = hex(d.trim);
  shaft(-15, 4, 4.5f, hex(0x5a3a24));
  D::circle(-17, 0, 5.2f, OUTLINE); D::circle(-17, 0, 4.2f, trim);
  D::roundRect(2, -13, 7.5f, 26, 2, Paint(OUTLINE));
  D::roundRect(3, -12, 5.5f, 24, 2, Paint(trim));
  Path p;
  p.move(8, -4.2f).line(L - 14, -3.6f).line(L, 0).line(L - 14, 3.6f).line(8, 4.2f);
  D::stroke(p, 1.5f, OUTLINE, true);
  D::fill(p, steel(-4, 4));
  D::line(10, 0, L - 22, 0, 1.2f, withA(hex(0x46505f), 0.85f), false);
}

void axe(const CharDef& d) {
  const float L = 98;
  shaft(-34, L - 2, 5, hex(0x6b4526));
  for (float x : {-28.f, 30.f, L - 40}) band(x, hex(d.trim));
  // Crescent head with the cutting edge on +y (leading side of an overhead swing).
  Path p;
  p.move(L - 34, -3).line(L - 8, -3).quad(L + 8, 16, L + 4, 40).quad(L - 18, 54, L - 42, 40).quad(L - 28, 18, L - 34, -3);
  D::stroke(p, 2, OUTLINE, true);
  D::fill(p, Paint::linear3({0, -3}, {0, 46}, hex(0x5a5f66), hex(0x9aa1a9), hex(0xd9dee3)));
  Path e;
  e.move(L + 2, 38).quad(L - 18, 50, L - 39, 38);
  D::stroke(e, 2, withA(WHITE, 0.75f));
  Path s;
  s.move(L - 28, -3).line(L - 14, -3).line(L - 22, -18);
  D::stroke(s, 1.5f, OUTLINE, true);
  D::fill(s, Paint(hex(0x4a4f55)));
  D::circle(L - 21, 6, 3, hex(d.trim));
}

void glaive(const CharDef& d) {
  const float L = 126;
  shaft(-42, L - 30, 4, hex(0x3b2a1f));
  for (float x : {-36.f, 20.f, L - 36}) band(x, hex(d.trim));
  Path p;
  p.move(L - 34, -4).line(L + 8, -10).quad(L - 2, 14, L - 34, 7);
  D::stroke(p, 1.8f, OUTLINE, true);
  D::fill(p, steel(-10, 12));
  Path e;
  e.move(L + 5, -7).quad(L - 4, 10, L - 30, 6);
  D::stroke(e, 1.4f, withA(WHITE, 0.8f));
  D::roundRect(L - 39, -7, 8, 15, 2, Paint(OUTLINE));
  D::roundRect(L - 38, -6, 6, 13, 2, Paint(hex(d.trim)));
}
}  // namespace

namespace Weapons {
float len(const CharDef& d) {
  return d.weapon == Weapon::Sword ? 84.f : d.weapon == Weapon::Axe ? 98.f : 126.f;
}

void draw(const CharDef& d, bool glint) {
  if (d.weapon == Weapon::Sword) sword(d);
  else if (d.weapon == Weapon::Axe) axe(d);
  else glaive(d);
  if (!glint) return;
  D::save();
  D::additive(true);
  D::translate(len(d) - 6, 0);
  Col c = rgb255(255, 240, 190, 0.95f);
  D::radial(0, 0, 14, withA(c, 0.5f), withA(c, 0));
  for (int i = 0; i < 2; i++) {
    D::rotate(PI / 4);
    D::quad({0, -18}, {2.5f, 0}, {0, 18}, {-2.5f, 0}, c, c, c, c);
    D::quad({-18, 0}, {0, 2.5f}, {18, 0}, {0, -2.5f}, c, c, c, c);
  }
  D::restore();
}

// Ribbon between successive tip/base samples, additive-blended.
void drawTrail(const Fighter& f) {
  const auto& tr = f.anim.trail;
  if (tr.size() < 2) return;
  bool heavy = tr.back().heavy;
  Col col = heavy ? rgb255(255, 165, 70) : rgb255(190, 225, 255);
  D::save();
  D::additive(true);
  for (size_t i = 1; i < tr.size(); i++) {
    const TrailPt& a = tr[i - 1];
    const TrailPt& b = tr[i];
    float al0 = std::fmax(0.f, 1 - a.age / 7.f) * (heavy ? 0.75f : 0.6f);
    float al1 = std::fmax(0.f, 1 - b.age / 7.f) * (heavy ? 0.75f : 0.6f);
    D::quad({a.tx, a.ty}, {b.tx, b.ty}, {b.bx, b.by}, {a.bx, a.by},
            withA(col, al0), withA(col, al1), withA(col, al1 * 0.2f), withA(col, al0 * 0.2f));
  }
  for (size_t i = 1; i < tr.size(); i++)
    D::line(tr[i - 1].tx, tr[i - 1].ty, tr[i].tx, tr[i].ty, heavy ? 3.f : 2.f, withA(WHITE, 0.7f));
  D::restore();
}
}  // namespace Weapons
