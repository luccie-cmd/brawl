#include "hud.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "../game/game.h"
#include "../gfx/draw.h"
#include "../gfx/font.h"

namespace {
Path crest(float x, float y, float r) {  // heater shield
  Path p;
  p.move(x - r, y - r).line(x + r, y - r).line(x + r, y + r * 0.2f).line(x + r * 0.55f, y + r * 0.8f);
  p.line(x, y + r * 1.15f).line(x - r * 0.55f, y + r * 0.8f).line(x - r, y + r * 0.2f);
  return p;
}

// Crest, lives and a row of iron plates that heat up one by one as damage builds.
void panel(const Fighter& f, float x, float y, float w, float h, bool right) {
  float S = h / 96.f, r = 30 * S, ex = right ? x + w - r - 8 * S : x + r + 8 * S, ey = y + h / 2 - 2 * S;
  auto at = [&](float off) { return right ? x + w - off * S : x + off * S; };
  Align al = right ? RIGHT : LEFT;
  float sh = f.anim.dmgShake > 0 ? f.anim.dmgShake * 0.5f * S : 0;
  float jx = (frand() - 0.5f) * sh, jy = (frand() - 0.5f) * sh;
  Col cloth = hex(f.def->cloth);
  D::rectH(right ? x : ex, y + 12 * S, right ? ex - x : x + w - ex, h - 24 * S, rgb255(8, 6, 12, right ? 0.f : 0.85f), rgb255(8, 6, 12, right ? 0.85f : 0.f));
  D::fill(crest(ex, ey, r + 4 * S), Paint(f.team));
  D::fill(crest(ex, ey, r), Paint::linear({ex, ey - r}, {ex, ey + r}, shade(cloth, 0.25f), shade(cloth, -0.5f)));
  TextStyle em;
  em.px = 32 * S; em.col = hex(f.def->trim); em.weight = 0.16f;
  Txt::draw(std::string(1, f.def->name[0]), ex, ey, em);

  Txt::simple(f.def->name, at(84), y + 26 * S, 16 * S, f.team, al, 0.16f);
  Txt::simple(f.tag + " - " + weaponName(f.weapon), at(84), y + 76 * S, 11 * S, withA(WHITE, 0.8f), al, 0.14f);
  const int PLATES = 8;
  const float EACH = 25, pw = 24 * S, skew = 5 * S;
  for (int i = 0; i < PLATES; i++) {
    float fill = f.alive() ? clampf((f.damage - i * EACH) / EACH, 0, 1) : 0;
    float px = at(88 + i * 27.f) + jx - (right ? pw : 0), py = y + 41 * S + jy, ph = 20 * S;
    auto plate = [&](float w0, Col c) {
      float a = right ? px + pw - w0 : px, b = a + w0;
      D::quad({a + skew, py}, {b + skew, py}, {b, py + ph}, {a, py + ph}, c, c, c, c);
    };
    plate(pw, rgb255(58, 62, 74));
    if (fill > 0) plate(pw * fill, HUD::dmgColor(f.damage));
  }
  for (int i = 0; i < f.stocks; i++) {
    float sx = at(200 + i * 18.f), sy = y + 26 * S, k = 7 * S;
    D::quad({sx, sy - k}, {sx + k * 0.7f, sy}, {sx, sy + k}, {sx - k * 0.7f, sy}, f.team, f.team, f.team, f.team);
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
  // Iron in a forge: dull red, orange, yellow, white-hot.
  static const float P[5] = {0, 50, 100, 150, 220};
  static const float C[5][3] = {{120, 50, 50}, {190, 50, 36}, {245, 120, 30}, {255, 205, 70}, {255, 250, 230}};
  for (int i = 1; i < 5; i++) {
    if (p <= P[i]) {
      float t = (p - P[i - 1]) / (P[i] - P[i - 1]);
      return rgb255(lerpf(C[i - 1][0], C[i][0], t), lerpf(C[i - 1][1], C[i][1], t), lerpf(C[i - 1][2], C[i][2], t));
    }
  }
  return rgb255(255, 250, 230);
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
  if (g.over > 20) bigText(v, "DUEL OVER", WHITE, std::fmin(0.9f, 0.5f + g.over / 60.f));
}
}  // namespace HUD
