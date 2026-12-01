#include "camera.h"
#include <algorithm>
#include "../gfx/draw.h"

void Camera::update(const std::vector<Fighter>& fighters, float shake) {
  float Hs = H / 900.f;
  float minX = -220, maxX = 220, minY = -260, maxY = 40;
  for (const Fighter& f : fighters) {
    if (!f.alive()) continue;
    minX = std::min(minX, f.x); maxX = std::max(maxX, f.x);
    minY = std::min(minY, f.y - f.h()); maxY = std::max(maxY, f.y);
  }
  float bw = maxX - minX + 560, bh = maxY - minY + 440;
  float tz = clampf(std::min(W / bw, H / bh), 0.42f * Hs, 1.15f * Hs);
  float tx = (minX + maxX) / 2, ty = (minY + maxY) / 2 - 20;
  if (!init) { x = tx; y = ty; z = tz; init = true; }
  x += (tx - x) * 0.09f;
  y += (ty - y) * 0.09f;
  z += (tz - z) * 0.06f;
  float s = shake * Hs;
  sx = (frand() * 2 - 1) * s;
  sy = (frand() * 2 - 1) * s;
}

void Camera::apply(const View& v) const {
  D::setTransform(z, 0, 0, z, v.x + v.w / 2 - x * z + sx, v.y + v.h / 2 - y * z + sy);
}

Vec2 Camera::toScreen(float wx, float wy) const {
  return {W / 2 + (wx - x) * z, H / 2 + (wy - y) * z};
}
