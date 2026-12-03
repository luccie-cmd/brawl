// Shared drawing helpers for fighter body parts (internal to the render module).
#pragma once
#include "../game/fighter.h"
#include "../gfx/draw.h"

namespace PartsUtil {
inline void glowSlit(float x0, float y0, float x1, float y1, Col c, float w = 2.2f) {
  D::save();
  D::additive(true);
  D::line(x0, y0, x1, y1, w * 4, withA(c, 0.18f));
  D::line(x0, y0, x1, y1, w * 2.2f, withA(c, 0.3f));
  D::restore();
  D::line(x0, y0, x1, y1, w, c);
}
inline Paint helmFill(const Fighter& f, float r, float hy) {
  Col a = hex(f.def->armor);
  return Paint::linear3({0, hy - r}, {0, hy + r}, shade(a, 0.35f), a, shade(a, -0.45f));
}
inline void shape(const Path& p, const Paint& paint, float lw = 2.2f) {
  D::stroke(p, lw, OUTLINE, true);
  D::fill(p, paint);
}
}  // namespace PartsUtil
