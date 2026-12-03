#include "hud.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "../game/game.h"
#include "../gfx/draw.h"
#include "../gfx/font.h"

namespace {
// Portrait whose ring and glow carry the damage colour, plus stocks and weapon.
void panel(const Fighter& f, float x, float y, float w, float h, bool right) {
  float S = h / 96.f, er = 40 * S, ex = right ? x + w - er - 6 * S : x + er + 6 * S, ey = y + h / 2;
  auto at = [&](float off) { return right ? x + w - off * S : x + off * S; };
  Align al = right ? RIGHT : LEFT;
  D::roundRect(x, y + 14 * S, w, h - 28 * S, 14 * S, Paint::linear({0, y}, {0, y + h}, rgb255(18, 14, 24, 0.82f), rgb255(6, 4, 10, 0.9f)));
  float sh = f.anim.dmgShake > 0 ? f.anim.dmgShake * 0.5f * S : 0;
  ex += (frand() - 0.5f) * sh; ey += (frand() - 0.5f) * sh;

  Col dmg = f.alive() ? HUD::dmgColor(f.damage) : rgb255(60, 56, 66), cloth = hex(f.def->cloth);
  D::save(); D::additive(true); D::radial(ex, ey, er * 1.6f, withA(dmg, 0.35f), withA(dmg, 0)); D::restore();
  D::circle(ex, ey, er + 3 * S, rgb255(8, 6, 12));
  D::circle(ex, ey, er, dmg);
  D::fill(Path().arc(ex, ey, er - 9 * S, 0, TAU, 40), Paint::radial({ex, ey - er * 0.4f}, er * 1.3f, shade(cloth, 0.3f), shade(cloth, -0.5f)));
  TextStyle em;
  em.px = 34 * S; em.col = hex(f.def->trim); em.weight = 0.16f;
  Txt::draw(std::string(1, f.def->name[0]), ex, ey, em);

  Txt::simple(f.tag + "  " + f.def->name, at(100), y + 34 * S, 16 * S, f.team, al, 0.16f);
  Txt::simple(weaponName(f.weapon), at(100), y + 54 * S, 11 * S, withA(WHITE, f.weapon == Weapon::Fists ? 0.4f : 0.8f), al, 0.14f);
  for (int i = 0; i < f.stocks; i++) {
    float sx = at(106 + i * 18.f), sy = y + 71 * S;
    D::circle(sx, sy, 6.5f * S, rgb255(8, 6, 12));
    D::circle(sx, sy, 5 * S, f.team);
  }
}

// Combo counter, shown on the side of the player landing it.
void combo(const Fighter& victim, const View& v, float top, float S) {
  const Anim& A = victim.anim;
  if (A.comboT <= 0) return;
  bool left = victim.idx == 1;
  float al = std::fmin(1.f, A.comboT / 20.f), x = left ? v.x + 34 : v.x + v.w - 34;
  TextStyle ts;
  ts.px = (34 + 2.f * std::min(A.comboN, 8)) * S * (victim.anim.flash > 0 ? 1.15f : 1.f);
  ts.col = withA(A.comboN >= 5 ? hex(0xff8a3c) : hex(0xffd76a), al);
  ts.align = left ? LEFT : RIGHT; ts.weight = 0.16f;
  ts.outline = withA(BLACK, 0.8f * al); ts.outlineW = 2.5f;
  Txt::draw(std::to_string(A.comboN) + " HIT COMBO", x, top, ts);
  Txt::simple(std::to_string((int)(A.comboD + 0.5f)) + " DAMAGE", x, top + 32 * S, 15 * S, withA(WHITE, 0.85f * al), ts.align, 0.14f);
}

void offscreen(Game& g, const View& v) {
  const float m = 46;
  for (const Fighter& f : g.fighters) {
    if (!f.alive()) continue;
    Vec2 s = g.cam.toScreen(f.x, f.y - f.h() / 2);
    if (s.x > -10 && s.x < v.w + 10 && s.y > -10 && s.y < v.h + 10) continue;
    float bx = clampf(s.x, m, v.w - m), by = clampf(s.y, m + 110, v.h - m);
    float ang = std::atan2(s.y - by, s.x - bx);
    D::save();
    D::translate(v.x + bx, v.y + by);
    D::tri({std::cos(ang) * 40, std::sin(ang) * 40}, {std::cos(ang + 0.5f) * 26, std::sin(ang + 0.5f) * 26},
           {std::cos(ang - 0.5f) * 26, std::sin(ang - 0.5f) * 26}, f.team, f.team, f.team);
    D::circle(0, 0, 30, HUD::dmgColor(f.damage));
    D::circle(0, 0, 27, rgb255(10, 8, 14, 0.9f));
    Txt::simple(f.tag, 0, 0, 17, f.team, CENTER, 0.15f);
    D::restore();
  }
}

void bigText(const View& v, const std::string& s, Col c, float scale) {
  TextStyle ts;
  ts.px = v.h * 0.16f * scale; ts.col = c; ts.weight = 0.15f;
  ts.outline = rgb255(8, 5, 12, 0.9f); ts.outlineW = 5;
  ts.glow = c; ts.glowR = 30;
  Txt::draw(s, v.x + v.w / 2, v.y + v.h * 0.42f, ts);
}
}  // namespace

namespace HUD {
Col dmgColor(float p) {
  static const float P[5] = {0, 50, 100, 150, 220};
  static const float C[5][3] = {{255, 255, 255}, {255, 224, 110}, {255, 140, 40}, {230, 40, 40}, {130, 10, 20}};
  for (int i = 1; i < 5; i++) {
    if (p <= P[i]) {
      float t = (p - P[i - 1]) / (P[i] - P[i - 1]);
      return rgb255(lerpf(C[i - 1][0], C[i][0], t), lerpf(C[i - 1][1], C[i][1], t), lerpf(C[i - 1][2], C[i][2], t));
    }
  }
  return rgb255(130, 10, 20);
}

void draw(Game& g, const View& v) {
  D::resetTransform();
  float ph = clampf(v.h * 0.11f, 70, 104), pw = ph * 3.2f;
  for (size_t i = 0; i < g.fighters.size(); i++) {
    float x = i == 0 ? v.x + 24 : v.x + v.w - pw - 24;
    panel(g.fighters[i], x, v.y + 16, pw, ph, i == 1);
  }
  for (const Fighter& f : g.fighters) combo(f, v, v.y + ph + 50, ph / 96.f);
  offscreen(g, v);
  if (g.countdown > 0) {
    int n = (g.countdown + 59) / 60;
    float k = (g.countdown % 60) / 60.f;
    bigText(v, std::to_string(n), hex(0xffe6a8), 0.8f + k * 0.5f);
  } else if (g.fightT > 0) {
    bigText(v, "FIGHT!", hex(0xffcf5a), 1 + g.fightT / 120.f);
  }
  if (g.over > 20) bigText(v, "GAME!", WHITE, std::fmin(1.1f, 0.6f + g.over / 60.f));
}
}  // namespace HUD
