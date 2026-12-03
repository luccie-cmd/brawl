#include "indicator.h"
#include <cmath>
#include "../gfx/draw.h"
#include "../gfx/font.h"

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

void draw(const Fighter& f) {
  if (!f.anim.hasPose) return;
  float y = f.y - f.h() - 34;
  TextStyle ts;
  ts.px = 16; ts.col = f.team; ts.weight = 0.16f;
  ts.outline = withA(rgb255(8, 6, 12), 0.85f); ts.outlineW = 2;
  Txt::draw(f.tag, f.x, y, ts);
  D::tri({f.x - 6, y + 13}, {f.x + 6, y + 13}, {f.x, y + 21}, f.team, f.team, f.team);
}
}  // namespace Indicator
