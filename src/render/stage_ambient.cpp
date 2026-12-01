// Ambient weather particles, foreground silhouettes and the final color grade / vignette.
#include <algorithm>
#include <cmath>
#include "../gfx/draw.h"
#include "stage_render.h"

namespace {
constexpr size_t MAX_MOTES = 170;

StageFx::Mote spawn(const StageFx& st, const Camera& cam, bool initial) {
  const StageDef& sd = *st.sd;
  float hw = cam.W / 2 / cam.z + 200, hh = cam.H / 2 / cam.z + 200;
  StageFx::Mote p{};
  p.x = frand(cam.x - hw, cam.x + hw);
  p.max = frand(200, 380); p.r = frand(1, 3.2f); p.ph = frand() * 6;
  if (sd.theme == Theme::Keep) {
    p.y = initial ? frand(cam.y - hh, cam.y + hh) : cam.y + hh;
    p.vx = frand(-0.4f, 0.6f); p.vy = frand(-2.4f, -0.8f);
  } else if (sd.theme == Theme::Frost) {
    p.y = initial ? frand(cam.y - hh, cam.y + hh) : cam.y - hh;
    p.vx = frand(-1.6f, -0.4f); p.vy = frand(0.8f, 2.4f); p.r = frand(1.2f, 3.6f);
  } else {
    p.y = frand(cam.y - hh, cam.y + hh);
    p.vx = frand(-0.3f, 0.3f); p.vy = frand(-0.4f, 0.2f);
    p.leaf = frand() < 0.25f;
    if (p.leaf) { p.vy = frand(0.6f, 1.4f); if (!initial) p.y = cam.y - hh; }
  }
  if (initial) p.life = frand() * p.max * 0.5f;
  return p;
}
}  // namespace

namespace SR {
void update(StageFx& st, const Camera& cam) {
  if (!st.seeded) {
    for (size_t i = 0; i < MAX_MOTES; i++) st.parts.push_back(spawn(st, cam, true));
    st.seeded = true;
  }
  for (auto& p : st.parts) {
    p.life++; p.ph += 0.05f;
    p.x += p.vx + std::sin(p.ph) * 0.4f; p.y += p.vy;
  }
  st.parts.erase(std::remove_if(st.parts.begin(), st.parts.end(), [](const StageFx::Mote& m) { return m.life >= m.max; }),
                 st.parts.end());
  while (st.parts.size() < MAX_MOTES) st.parts.push_back(spawn(st, cam, false));
}

void drawFront(const StageFx& st, const Camera& cam, const View& v, int) {
  const StageDef& sd = *st.sd;
  D::save();
  D::additive(sd.theme != Theme::Frost);
  for (const auto& p : st.parts) {
    float a = std::fmin(1.f, std::fmin(p.life / 30, (p.max - p.life) / 40));
    if (a <= 0) continue;
    if (sd.theme == Theme::Keep) {
      float fl = 0.6f + 0.4f * std::sin(p.ph * 3);
      D::circle(p.x, p.y, p.r, rgb255(255, 140 + p.r * 30, 60, a * fl));
      D::radial(p.x, p.y, p.r * 4, rgb255(255, 120, 40, a * 0.2f), rgb255(255, 120, 40, 0));
    } else if (sd.theme == Theme::Frost) {
      D::circle(p.x, p.y, p.r, rgb255(240, 248, 255, a * 0.85f));
    } else if (p.leaf) {
      D::save(); D::additive(false);
      D::ellipse(p.x, p.y, 5, 2.2f, p.ph, rgb255(120, 170, 60, a * 0.85f));
      D::restore();
    } else {
      float pulse = 0.5f + 0.5f * std::sin(p.ph * 2);
      D::circle(p.x, p.y, p.r * 0.8f, rgb255(190, 255, 150, a * pulse * 0.9f));
      D::radial(p.x, p.y, p.r * 5, rgb255(150, 255, 170, a * pulse * 0.25f), rgb255(150, 255, 170, 0));
    }
  }
  D::restore();
  // Foreground silhouettes (parallax > 1 = closer than the action).
  layerTf(cam, 1.3f, v);
  Col sil = rgb255(6, 4, 8, 0.88f);
  for (const auto& r : st.fg) {
    Path p;
    p.move(r.x, 900).quad(r.x + r.w * 0.2f, 560 - r.h, r.x + r.w * 0.5f, 560 - r.h * 0.8f)
        .quad(r.x + r.w * 0.8f, 560 - r.h, r.x + r.w, 900);
    D::fill(p, Paint(sil));
    D::rect(r.x, 900, r.w, 600, sil);
  }
}

void drawGrade(const StageFx& st, const View& v) {
  D::resetTransform();
  D::rect(v.x, v.y, v.w, v.h, withA(hex(st.sd->grade), 0.07f));
  float cx = v.x + v.w / 2, cy = v.y + v.h / 2;
  float r0 = std::fmin(v.w, v.h) * 0.35f, r1 = std::fmax(v.w, v.h) * 0.75f;
  D::annulus(cx, cy, r0, r1, withA(BLACK, 0), withA(BLACK, 0.6f));
}
}  // namespace SR
