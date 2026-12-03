// Stage background: sky, celestial glow, stars/aurora/god-rays, parallax ridges and silhouettes.
#include <cmath>
#include "../gfx/draw.h"
#include "stage_render.h"

namespace {
void nebula(const View& v, int t) {
  D::save(); D::additive(true);
  const float N[4][5] = {{0.3f, 0.35f, 0.35f, 0.5f, 0}, {0.7f, 0.2f, 0.3f, 0.35f, 1}, {0.55f, 0.55f, 0.4f, 0.3f, 0}, {0.1f, 0.15f, 0.25f, 0.3f, 1}};
  for (auto& n : N) {
    float x = v.x + v.w * n[0] + std::sin(t * 0.002f + n[1] * 9) * 20, y = v.y + v.h * n[1];
    Col c = n[4] > 0 ? rgb255(80, 200, 255) : rgb255(200, 90, 255);
    D::radial(x, y, v.w * n[2], withA(c, 0.12f * n[3] * 2), withA(c, 0));
  }
  D::restore();
}

void sky(const StageFx& st, const Camera& cam, const View& v, int t) {
  const StageDef& sd = *st.sd;
  float Hs = v.h / 900.f;
  for (int i = 0; i < 3; i++) {
    float y0 = v.y + v.h * i / 3.f, y1 = v.y + v.h * (i + 1) / 3.f;
    D::rectV(v.x, y0, v.w, y1 - y0 + 0.5f, hex(sd.sky[i]), hex(sd.sky[i + 1]));
  }
  float starA = sd.theme == Theme::Keep ? 0.5f : sd.theme == Theme::Frost ? 0.9f : sd.theme == Theme::Astral ? 1.f : 0.f;
  if (starA > 0) {
    float yk = sd.theme == Theme::Keep ? 0.6f : sd.theme == Theme::Astral ? 1.6f : 1.f;
    for (const auto& s : st.stars) {
      float a = (0.4f + 0.6f * std::fabs(std::sin(t * 0.02f + s.tw))) * starA;
      D::rect(v.x + s.x * v.w, v.y + s.y * v.h * yk, s.r * Hs, s.r * Hs, withA(WHITE, a));
    }
  }
  if (sd.theme == Theme::Astral) nebula(v, t);
  float sx = v.x + v.w * sd.sunX - cam.x * 0.03f * Hs, sy = v.y + v.h * sd.sunY - cam.y * 0.03f * Hs;
  float r = sd.sunR * Hs;
  Col sc = hex(sd.sunCol);
  D::save();
  D::additive(true);
  D::radial(sx, sy, r * 4.5f, withA(sc, 0.3f), withA(sc, 0));
  D::radial(sx, sy, r * 1.8f, withA(sc, 0.35f), withA(sc, 0));
  D::circle(sx, sy, r, withA(sc, 0.95f));
  D::restore();
  if (sd.moon) {
    const float cr[3][3] = {{-0.3f, -0.2f, 0.22f}, {0.25f, 0.3f, 0.16f}, {0.1f, -0.45f, 0.1f}};
    for (auto& c : cr) D::circle(sx + c[0] * r, sy + c[1] * r, c[2] * r, rgb255(120, 140, 170, 0.25f));
  }
  if (sd.theme == Theme::Astral) {  // ringed planet
    Path ring; ring.ellipse(sx, sy, r * 2.1f, r * 0.42f, -0.35f, 0, TAU, 40);
    D::stroke(ring, 4 * Hs, rgb255(230, 200, 255, 0.55f), true);
  }
  if (sd.theme == Theme::Dunes) {  // drifting high clouds
    for (int i = 0; i < 5; i++) {
      float cx = v.x + std::fmod(i * 0.29f * v.w + t * 0.15f * (1 + i % 2), v.w * 1.3f) - v.w * 0.15f;
      float cy = v.y + v.h * (0.08f + i * 0.045f);
      D::ellipse(cx, cy, v.w * 0.09f, v.h * 0.018f, 0, rgb255(255, 250, 240, 0.35f));
      D::ellipse(cx + v.w * 0.04f, cy - v.h * 0.01f, v.w * 0.05f, v.h * 0.016f, 0, rgb255(255, 250, 240, 0.3f));
    }
  }
  if (sd.theme == Theme::Forge) {  // smoke columns over the caldera
    for (int i = 0; i < 4; i++) {
      float x = v.x + v.w * (0.15f + i * 0.24f) + std::sin(t * 0.007f + i) * 20;
      D::quad({x - v.w * 0.03f, v.y + v.h * 0.6f}, {x + v.w * 0.03f, v.y + v.h * 0.6f},
              {x + v.w * 0.12f, v.y}, {x - v.w * 0.06f, v.y},
              rgb255(30, 12, 10, 0.28f), rgb255(30, 12, 10, 0.28f), rgb255(20, 8, 8, 0), rgb255(20, 8, 8, 0));
    }
  }
  if (sd.theme == Theme::Frost) {  // aurora ribbons
    D::save(); D::additive(true);
    for (int b = 0; b < 3; b++) {
      Col c = b == 1 ? rgb255(120, 255, 200) : rgb255(90, 200, 255);
      float w = v.h * 0.025f;
      for (int i = 0; i < 40; i++) {
        auto yAt = [&](int k) { return v.y + v.h * (0.16f + b * 0.06f) + std::sin(k * 0.35f + t * 0.012f + b) * v.h * 0.04f; };
        float x0 = v.x + v.w * i / 40.f, x1 = v.x + v.w * (i + 1) / 40.f, y0 = yAt(i), y1 = yAt(i + 1);
        Col e = withA(c, 0), m = withA(c, b == 1 ? 0.12f : 0.1f);
        D::quad({x0, y0 - w}, {x1, y1 - w}, {x1, y1}, {x0, y0}, e, e, m, m);
        D::quad({x0, y0}, {x1, y1}, {x1, y1 + w}, {x0, y0 + w}, m, m, e, e);
      }
    }
    D::restore();
  }
  if (sd.theme == Theme::Temple) {  // god rays
    D::save(); D::additive(true);
    Col c = rgb255(220, 255, 190);
    for (int i = 0; i < 6; i++) {
      float x = v.x + v.w * (0.1f + i * 0.14f) + std::sin(t * 0.01f + i) * 30;
      D::quad({x, v.y}, {x + v.w * 0.05f, v.y}, {x + v.w * 0.2f, v.y + v.h}, {x + v.w * 0.08f, v.y + v.h},
              withA(c, 0.12f), withA(c, 0.12f), withA(c, 0), withA(c, 0));
    }
    D::restore();
  }
}

void prop(const StageDef& sd, const StageFx::Prop& p, float base, int t, Col c) {
  float x = p.x, top = base - p.h;
  if (sd.theme == Theme::Keep) {
    D::rect(x, top, p.w, p.h + 600, c);
    for (float i = 0; i < p.w; i += 12) D::rect(x + i, top - 10, 7, 10, c);
    if (p.r > 0.5f) D::tri({x - 6, top - 10}, {x + p.w / 2, top - 70 - p.r * 40}, {x + p.w + 6, top - 10}, c, c, c);
    float fl = 0.6f + 0.4f * std::sin(t * 0.2f + p.r * 30);
    for (float wy = top + 20; wy < base - 20; wy += 46) D::rect(x + p.w / 2 - 3, wy, 6, 12, rgb255(255, 170, 80, 0.55f * fl));
  } else if (sd.theme == Theme::Frost) {
    float w = p.w * 1.3f;
    for (int k = 0; k < 4; k++) {
      float y0 = top + k * p.h * 0.22f, ww = w * (0.35f + k * 0.2f);
      D::tri({x, y0}, {x + ww / 2, y0 + p.h * 0.32f}, {x - ww / 2, y0 + p.h * 0.32f}, c, c, c);
    }
    D::rect(x - 4, base - p.h * 0.1f, 8, p.h * 0.1f + 600, c);
  } else if (sd.theme == Theme::Dunes) {
    if (p.r > 0.55f) {  // sandstone arch
      float w = p.w * 2.2f;
      D::rect(x, top, w, p.h * 0.22f, c);
      D::rect(x, top, p.w * 0.45f, p.h + 600, c);
      D::rect(x + w - p.w * 0.45f, top, p.w * 0.45f, p.h + 600, c);
    } else {  // obelisk
      D::rect(x, top + 30, p.w * 0.35f, p.h + 600, c);
      D::tri({x, top + 30}, {x + p.w * 0.175f, top}, {x + p.w * 0.35f, top + 30}, c, c, c);
    }
  } else if (sd.theme == Theme::Forge) {  // smokestacks with glowing mouths
    float w = p.w * 0.5f;
    D::quad({x, top}, {x + w, top}, {x + w * 1.3f, base + 600}, {x - w * 0.3f, base + 600}, c, c, c, c);
    D::rect(x - 4, top - 8, w + 8, 10, c);
    float fl = 0.6f + 0.4f * std::sin(t * 0.15f + p.r * 20);
    D::save(); D::additive(true);
    D::radial(x + w / 2, top - 6, w * 1.6f, rgb255(255, 110, 30, 0.45f * fl), rgb255(255, 60, 10, 0));
    D::restore();
  } else if (sd.theme == Theme::Astral) {  // floating crystal spires
    float bob = std::sin(t * 0.02f + p.r * 10) * 12, cy = top + bob, w = p.w * 0.4f;
    D::quad({x, cy}, {x + w, cy + p.h * 0.35f}, {x, cy + p.h * 0.7f}, {x - w, cy + p.h * 0.35f}, c, c, c, c);
    D::save(); D::additive(true);
    Col g = rgb255(170, 120, 255, 0.25f + 0.15f * std::sin(t * 0.04f + p.r * 7));
    D::quad({x, cy + p.h * 0.1f}, {x + w * 0.4f, cy + p.h * 0.35f}, {x, cy + p.h * 0.6f}, {x - w * 0.4f, cy + p.h * 0.35f}, g, g, g, g);
    D::restore();
  } else {
    D::rect(x, top, p.w * 0.6f, p.h + 600, c);
    D::rect(x - 8, top, p.w * 0.6f + 16, 14, c);
    D::rect(x - 4, top + 14, p.w * 0.6f + 8, 6, c);
    if (p.r > 0.6f) {  // little waterfall
      float fx = x + p.w * 0.6f + 10;
      D::rectV(fx, top + 20, 18, p.h + 200, rgb255(190, 255, 230, 0.35f), rgb255(190, 255, 230, 0.05f));
      for (int i = 0; i < 6; i++) {
        float yy = std::fmod(t * 4.f + i * 47, p.h + 160);
        D::rect(fx + 2 + (i % 3) * 5, top + 20 + yy, 2, 26, withA(WHITE, 0.25f));
      }
    }
  }
}
}  // namespace

namespace SR {
StageFx create(const StageDef& sd) {
  Rng rnd(sd.seed);
  StageFx st;
  st.sd = &sd;
  for (int L = 0; L < 3; L++) {
    StageFx::Layer layer;
    layer.base = sd.horizon + L * 70;
    layer.f = 0.1f + L * 0.15f;
    layer.col = sd.mount[L];
    float y = layer.base - 220;
    for (float x = -3400; x <= 3400; x += 50) {
      if (sd.theme == Theme::Dunes && (int)(x / 50) % 5 != 0) { layer.pts.push_back({x, y}); continue; }  // flat mesas
      float jag = sd.theme == Theme::Frost ? 130 : sd.theme == Theme::Astral ? 150 : sd.theme == Theme::Dunes ? 220 : 80;
      y += (rnd.next() - 0.5f) * jag;
      y = clampf(y, layer.base - 420 + L * 80, layer.base - 40);
      layer.pts.push_back({x, y});
    }
    st.layers.push_back(layer);
  }
  for (int i = 0; i < 18; i++) {
    float x = -2700 + i * 310 + rnd.next() * 140, h = 140 + rnd.next() * 280, w = 40 + rnd.next() * 70;
    st.props.push_back({x, h, w, rnd.next()});
  }
  for (int i = 0; i < 160; i++) {
    float x = rnd.next(), y = rnd.next() * 0.6f, r = rnd.next() * 1.4f + 0.3f;
    st.stars.push_back({x, y, r, rnd.next() * 6});
  }
  for (int i = 0; i <= 16; i++) st.rocks.push_back(rnd.next());
  for (int i = 0; i < 8; i++) {
    float x = -2400 + i * 640 + rnd.next() * 200, w = 220 + rnd.next() * 300;
    st.fg.push_back({x, w, 70 + rnd.next() * 120});
  }
  return st;
}

void layerTf(const Camera& cam, float f, const View& v) {
  float Hs = v.h / 900.f, z = Hs * lerpf(0.85f, cam.z / Hs, f);
  D::setTransform(z, 0, 0, z, v.x + v.w / 2 - cam.x * f * z, v.y + v.h / 2 - cam.y * f * z);
}

void drawBack(const StageFx& st, const Camera& cam, const View& v, int t) {
  const StageDef& sd = *st.sd;
  D::resetTransform();
  sky(st, cam, v, t);
  for (size_t i = 0; i < st.layers.size(); i++) {
    const auto& L = st.layers[i];
    layerTf(cam, L.f, v);
    Col c = hex(L.col);
    for (size_t k = 0; k + 1 < L.pts.size(); k++) {
      Vec2 a = L.pts[k], b = L.pts[k + 1];
      D::quad(a, b, {b.x, 2000}, {a.x, 2000}, c, c, c, c);
      if (sd.theme == Theme::Frost) {
        Col s = rgb255(235, 245, 255, 0.18f);
        D::quad(a, b, {b.x, b.y + 14}, {a.x, a.y + 14}, s, s, s, s);
      }
    }
    Col fog = hex(sd.fog);
    D::rectV(-5000, L.base - 260, 10000, 460, withA(fog, 0), withA(fog, 0.16f + i * 0.04f));
    D::rect(-5000, L.base + 200, 10000, 2000, withA(fog, 0.16f + i * 0.04f));
    if (i == 1) {
      layerTf(cam, 0.42f, v);
      Col pc = shade(hex(sd.mount[2]), -0.2f);
      for (const auto& p : st.props) prop(sd, p, sd.horizon + 140, t, pc);
    }
  }
}
}  // namespace SR
