#include "indicator.h"
#include <cmath>
#include "../game/duel.h"
#include "../gfx/draw.h"
#include "../gfx/font.h"

namespace {
void gem(float x, float y, float rx, float ry, Col c) {
  D::quad({x, y - ry}, {x + rx, y}, {x, y + ry}, {x - rx, y}, c, c, c, c);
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

// Three gems on a hanging banner, one per height. A guard lights its gem in team colour
// between two bars; an attack lights it gold (light) or magenta (heavy) while two
// sparks close in on it, and it flashes white while it can be parried.
void drawZones(const Fighter& f, float cx, float cy, int frame) {
  bool atk = f.state == St::Attack && f.hasAtk && f.t < f.startup() + f.move().active;
  if (!atk && !f.guard && f.state != St::Break) return;
  const Col back = withA(rgb255(8, 6, 12), 0.75f);
  const float W = 15, H = 33, GAP = 20;
  D::rect(cx - W, cy - H, 2 * W, 2 * H - 8, back);
  D::tri({cx - W, cy + H - 8}, {cx + W, cy + H - 8}, {cx, cy + H + 5}, back, back, back);
  if (f.state == St::Break) {  // grapple: a chain
    for (int i = -1; i <= 1; i++) D::annulus(cx, cy + i * 13.f - 2, 5, 9, hex(0x7dffb0), hex(0x7dffb0));
    return;
  }
  int zone = atk ? Duel::zoneOf(f.move()) : f.stance, left = f.startup() - f.t;
  int row = zone == HIGH ? -1 : zone == LOW ? 1 : 0;
  Col c = !atk ? f.team : f.heavyAtk() ? hex(0xff4fd8) : hex(0xffd23c);
  if (atk && left >= 0 && left <= Duel::parryWindow(f) && ((frame >> 1) & 1)) c = WHITE;
  for (int i = -1; i <= 1; i++)
    if (i != row) gem(cx, cy + i * GAP - 2, 5, 5, withA(WHITE, 0.28f));
  float y = cy + row * GAP - 2;
  gem(cx, y, f.heavyAtk() && atk ? 15.f : 12.f, 10, c);
  if (!atk) {
    for (int s = -1; s <= 1; s += 2) D::rect(cx + s * 20.f - 2, y - 10, 4, 20, c);
  } else if (left > 0) {
    float d = 17 + 26.f * left / f.startup();
    for (int s = -1; s <= 1; s += 2) gem(cx + s * d, y, 6, 4, c);
  }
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
