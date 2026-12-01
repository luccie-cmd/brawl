#include "hud.h"
#include <cmath>
#include <string>
#include "../game/game.h"
#include "../gfx/draw.h"
#include "../gfx/font.h"

namespace {
void panel(const Fighter& f, float x, float y, float w, float h, int frame) {
  float S = h / 96.f;
  D::roundRect(x, y, w, h, 14 * S, Paint::linear({0, y}, {0, y + h}, rgb255(18, 14, 24, 0.82f), rgb255(6, 4, 10, 0.9f)));
  D::roundRectStroke(x, y, w, h, 14 * S, 1, withA(WHITE, 0.08f));
  D::rect(x + 14 * S, y, w - 28 * S, 3 * S, f.team);

  // Emblem.
  float ex = x + 46 * S, ey = y + h / 2, er = 30 * S;
  Col cloth = hex(f.def->cloth);
  D::circle(ex, ey, er + 3 * S, f.team);
  D::fill(Path().arc(ex, ey, er, 0, TAU, 40), Paint::radial({ex, ey - er * 0.4f}, er * 1.3f, shade(cloth, 0.3f), shade(cloth, -0.5f)));
  TextStyle em;
  em.px = 32 * S; em.col = hex(f.def->trim); em.weight = 0.16f;
  Txt::draw(std::string(1, f.def->name[0]), ex, ey, em);

  float tx = x + 88 * S;
  Txt::simple(f.tag, tx, y + 20 * S, 15 * S, f.team, LEFT, 0.16f);
  Txt::simple(f.def->name, tx + 34 * S, y + 20 * S, 15 * S, withA(WHITE, 0.85f), LEFT, 0.14f);

  // Damage percent with hit shake.
  float sh = f.anim.dmgShake > 0 ? f.anim.dmgShake * 0.5f * S : 0;
  float dx = (frand() - 0.5f) * sh, dy = (frand() - 0.5f) * sh;
  int pct = (int)std::floor(f.damage);
  TextStyle ps;
  ps.px = 46 * S; ps.col = HUD::pctColor((float)pct); ps.align = LEFT; ps.weight = 0.16f;
  ps.outline = withA(BLACK, 0.8f); ps.outlineW = 2.5f * S;
  Txt::draw(f.alive() ? std::to_string(pct) + "%" : "-", tx + dx, y + 52 * S + dy, ps);

  // Stocks (little shields).
  for (int i = 0; i < f.stocks; i++) {
    float sx = x + w - 24 * S - i * 20 * S, sy = y + 22 * S;
    Path p;
    p.move(sx - 7 * S, sy - 7 * S).line(sx + 7 * S, sy - 7 * S).line(sx + 7 * S, sy + S)
        .quad(sx + 4 * S, sy + 7 * S, sx, sy + 10 * S, 5).quad(sx - 4 * S, sy + 7 * S, sx - 7 * S, sy + S, 5);
    D::stroke(p, 1.5f, withA(BLACK, 0.7f), true);
    D::fill(p, Paint(f.team));
  }

  // Stamina bar.
  float bx = tx, by = y + h - 18 * S, bw = w - (bx - x) - 18 * S, bh = 7 * S;
  D::roundRect(bx, by, bw, bh, bh / 2, Paint(withA(WHITE, 0.08f)));
  float k = f.stamina / 100.f;
  if (k > 0) {
    Paint p = f.exhausted ? Paint(((frame >> 3) & 1) ? hex(0xff4a4a) : hex(0x8a1d1d))
                          : Paint::linear({bx, 0}, {bx + bw, 0}, hex(0x5fd38a), hex(0xe8e07a));
    D::roundRect(bx, by, std::fmax(bh, bw * k), bh, bh / 2, p);
  }
  Txt::simple(f.exhausted ? "EXHAUSTED" : "STAMINA", x + w - 18 * S, by - 7 * S, 11 * S, withA(WHITE, 0.45f), RIGHT, 0.13f);
}

void offscreen(Game& g, const View& v) {
  const float m = 46;
  for (const Fighter& f : g.fighters) {
    if (!f.alive()) continue;
    Vec2 s = g.cam.toScreen(f.x, f.y - f.h() / 2);
    if (s.x > -10 && s.x < v.w + 10 && s.y > -10 && s.y < v.h + 10) continue;
    float bx = clampf(s.x, m, v.w - m), by = clampf(s.y, m, v.h - 150);
    float ang = std::atan2(s.y - by, s.x - bx);
    D::save();
    D::translate(v.x + bx, v.y + by);
    D::tri({std::cos(ang) * 40, std::sin(ang) * 40}, {std::cos(ang + 0.5f) * 26, std::sin(ang + 0.5f) * 26},
           {std::cos(ang - 0.5f) * 26, std::sin(ang - 0.5f) * 26}, f.team, f.team, f.team);
    D::circle(0, 0, 30, f.team);
    D::circle(0, 0, 27, rgb255(10, 8, 14, 0.9f));
    Txt::simple(std::to_string((int)f.damage) + "%", 0, 0, 17, HUD::pctColor(f.damage), CENTER, 0.15f);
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
Col pctColor(float p) {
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
  float ph = clampf(v.h * 0.11f, 70, 104), pw = ph * 3.6f;
  for (size_t i = 0; i < g.fighters.size(); i++) {
    float x = i == 0 ? v.x + 24 : v.x + v.w - pw - 24;
    panel(g.fighters[i], x, v.y + v.h - ph - 20, pw, ph, g.frame);
  }
  offscreen(g, v);
  if (g.countdown > 0) {
    int n = (g.countdown + 59) / 60;
    float k = (g.countdown % 60) / 60.f;
    bigText(v, std::to_string(n), hex(0xffe6a8), 0.8f + k * 0.5f);
  } else if (g.fightT > 0) {
    bigText(v, "CLASH!", hex(0xffcf5a), 1 + g.fightT / 120.f);
  }
  if (g.over > 20) bigText(v, "GAME!", WHITE, std::fmin(1.1f, 0.6f + g.over / 60.f));
}
}  // namespace HUD
