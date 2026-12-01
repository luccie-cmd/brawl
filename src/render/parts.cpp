#include "parts.h"
#include <cmath>
#include "../gfx/draw.h"
#include "pose.h"

namespace {
void glowSlit(float x0, float y0, float x1, float y1, Col c, float w = 2.2f) {
  D::save();
  D::additive(true);
  D::line(x0, y0, x1, y1, w * 4, withA(c, 0.18f));
  D::line(x0, y0, x1, y1, w * 2.2f, withA(c, 0.3f));
  D::restore();
  D::line(x0, y0, x1, y1, w, c);
}
Paint helmFill(const Fighter& f, float r, float hy) {
  Col a = hex(f.def->armor);
  return Paint::linear3({0, hy - r}, {0, hy + r}, shade(a, 0.35f), a, shade(a, -0.45f));
}
void shape(const Path& p, const Paint& paint, float lw = 2.2f) {
  D::stroke(p, lw, OUTLINE, true);
  D::fill(p, paint);
}
}  // namespace

namespace Parts {
void tickCape(Fighter& f, const Pose& P) {
  float h = f.h(), seg = h * 0.085f;
  Anim& A = f.anim;
  Vec2 an = PoseSys::toWorld(f, P, {-h * 0.08f, -h * 0.76f}, true);
  CapePt* c = A.cape;
  if (!A.hasCape) {
    for (int i = 0; i < CAPE_N; i++) {
      float x = an.x - f.facing * i * 2.f, y = an.y + i * seg;
      c[i] = {x, y, x, y};
    }
    A.hasCape = true;
  }
  c[0] = {an.x, an.y, an.x, an.y};
  float wind = std::sin(A.t * 0.05f + f.idx * 2) * 0.12f;
  for (int i = 1; i < CAPE_N; i++) {
    CapePt& p = c[i];
    float vx = (p.x - p.px) * 0.9f, vy = (p.y - p.py) * 0.9f;
    p.px = p.x; p.py = p.y;
    p.x += vx - f.facing * 0.22f + wind;
    p.y += vy + 0.6f;
  }
  for (int it = 0; it < 3; it++) {
    for (int i = 1; i < CAPE_N; i++) {
      CapePt& a = c[i - 1];
      CapePt& b = c[i];
      float dx = b.x - a.x, dy = b.y - a.y, dd = std::hypot(dx, dy);
      if (dd < 1e-4f) dd = 1;
      float k = (dd - seg) / dd;
      b.x -= dx * k; b.y -= dy * k;
      if ((b.x - an.x) * f.facing > 3) b.x = an.x + f.facing * 3.f;  // keep behind the body
    }
  }
}

void drawCape(const Fighter& f, float alpha) {
  if (!f.anim.hasCape) return;
  const CapePt* c = f.anim.cape;
  Col col = hex(f.def->cloth);
  Vec2 L[CAPE_N], R[CAPE_N];
  for (int i = 0; i < CAPE_N; i++) {
    const CapePt& o = c[i > 0 ? i - 1 : 0];
    const CapePt& q = c[i < CAPE_N - 1 ? i + 1 : CAPE_N - 1];
    float dx = q.x - o.x, dy = q.y - o.y, m = std::hypot(dx, dy);
    if (m < 1e-4f) m = 1;
    float nx = -dy / m, ny = dx / m, w = f.h() * (0.05f + i * 0.016f);
    L[i] = {c[i].x + nx * w, c[i].y + ny * w};
    R[i] = {c[i].x - nx * w, c[i].y - ny * w};
  }
  D::save();
  D::setAlpha(D::alpha() * alpha);
  Path outline;
  for (int i = 0; i < CAPE_N; i++) outline.line(L[i].x, L[i].y);
  const CapePt& e = c[CAPE_N - 1];
  outline.line(e.x, e.y + 4);  // tattered hem notch
  for (int i = CAPE_N - 1; i >= 0; i--) outline.line(R[i].x, R[i].y);
  D::stroke(outline, 2.5f, OUTLINE, true);
  D::strip(L, R, CAPE_N, shade(col, -0.2f), shade(col, -0.55f));
  D::restore();
}

void drawTorso(const Fighter& f, const Pose& P, float shY) {
  float h = f.h(), b = f.def->bulk, hip = P.hipY;
  float sw = h * 0.15f * b, ww = h * 0.11f * b;
  Col armor = hex(f.def->armor), dark = hex(f.def->dark), trim = hex(f.def->trim), cloth = hex(f.def->cloth);
  Path t;
  t.move(-ww, hip + 3).line(-sw, shY + 5).quad(0, shY - 9, sw, shY + 3).line(ww * 1.05f, hip + 3);
  shape(t, Paint::linear3({-sw, 0}, {sw, 0}, shade(armor, -0.5f), armor, shade(armor, 0.35f)), 2.5f);
  for (float k : {0.45f, 0.68f}) {
    float y = lerpf(shY, hip, k);
    D::line(-ww * 1.05f, y, ww * 1.1f, y + 1, 1.5f, withA(BLACK, 0.3f), false);
  }
  Path ridge;
  ridge.move(sw * 0.3f, shY + 3).quad(sw * 0.75f, (shY + hip) / 2, ww * 0.6f, hip - 4, 6);
  D::stroke(ridge, 1.5f, withA(WHITE, 0.3f));
  Path collar;
  collar.move(-sw * 0.5f, shY + 1).quad(0, shY - 4, sw * 0.6f, shY + 1, 6);
  D::stroke(collar, 2.5f, trim);
  // Belt + buckle.
  D::rect(-ww * 1.08f - 1, hip - 6, ww * 2.2f + 2, 10, OUTLINE);
  D::rect(-ww * 1.08f, hip - 5, ww * 2.2f, 8, shade(dark, -0.2f));
  D::rect(ww * 0.4f, hip - 4, 6, 6, trim);
  // Front tabard.
  float sway = std::sin(f.anim.t * 0.08f) * 1.5f - clampf(f.vx * f.facing * 0.5f, -5, 5);
  Path tb;
  tb.move(-ww * 0.2f, hip + 3).line(ww, hip + 3).line(ww * 0.9f + sway, hip + h * 0.2f).line(-ww * 0.1f + sway, hip + h * 0.19f);
  shape(tb, Paint(cloth), 2);
  D::line(ww * 0.4f, hip + 5, ww * 0.4f + sway, hip + h * 0.18f, 1.5f, trim, false);
}

void drawHead(const Fighter& f, float hx, float hy) {
  const CharDef& d = *f.def;
  float r = f.h() * 0.105f;
  Col visor = hex(d.visor), trim = hex(d.trim);
  if (d.id == ALDRIC) {
    float s = std::sin(f.anim.t * 0.07f) * 2;
    Path plume;
    plume.move(hx - 2, hy - r * 1.05f)
        .cubic(hx - r * 2.2f, hy - r * 1.6f, hx - r * 2.8f, hy + s, hx - r * 2.4f, hy + r * 0.9f + s)
        .quad(hx - r * 1.4f, hy - r * 0.2f, hx - r * 0.4f, hy - r * 0.5f);
    shape(plume, Paint(hex(d.cloth)));
    Path helm = D::roundRectPath(hx - r, hy - r * 1.1f, r * 2, r * 2.2f, r * 0.55f);
    shape(helm, helmFill(f, r, hy));
    D::line(hx + r * 0.55f, hy - r * 1.05f, hx + r * 0.55f, hy + r, 2, trim, false);
    glowSlit(hx - r * 0.1f, hy - r * 0.15f, hx + r * 0.95f, hy - r * 0.15f, visor);
  } else if (d.id == HROKA) {
    for (int side : {-1, 1}) {
      Path horn;
      horn.move(hx + side * r * 0.5f, hy - r * 0.6f)
          .quad(hx + side * r * 1.9f + r * 0.4f, hy - r * 0.9f, hx + side * r * 1.2f + r * 0.9f, hy - r * 2.3f)
          .quad(hx + side * r * 1.1f + r * 0.2f, hy - r * 1.2f, hx + side * r * 0.1f, hy - r * 0.95f);
      shape(horn, Paint(hex(0xe6d9bb)));
    }
    Path dome;
    dome.arc(hx, hy, r * 1.08f, PI, TAU, 14).line(hx + r * 1.08f, hy + r * 0.95f).line(hx - r * 1.08f, hy + r * 0.95f);
    shape(dome, helmFill(f, r, hy));
    Path beard;
    beard.move(hx - r * 0.3f, hy + r * 0.7f).line(hx + r * 1.1f, hy + r * 0.7f).line(hx + r * 0.5f, hy + r * 2);
    shape(beard, Paint(hex(0x5b3a22)));
    glowSlit(hx + r * 0.2f, hy - r * 0.05f, hx + r, hy - r * 0.05f, visor, 2.6f);
    glowSlit(hx + r * 0.6f, hy - r * 0.05f, hx + r * 0.6f, hy + r * 0.55f, visor, 1.8f);
  } else {
    Path helm;
    helm.move(hx + r * 1.05f, hy + r * 0.2f)
        .quad(hx + r * 1.1f, hy - r * 1.2f, hx - r * 0.2f, hy - r * 1.15f)
        .quad(hx - r * 1.4f, hy - r, hx - r * 2.1f, hy + r * 0.75f)
        .line(hx - r * 0.6f, hy + r * 0.4f).line(hx - r * 0.5f, hy + r).line(hx + r * 0.95f, hy + r * 0.95f);
    shape(helm, helmFill(f, r, hy));
    Path crest;
    crest.move(hx + r * 0.6f, hy - r).quad(hx - r * 0.4f, hy - r * 2, hx - r * 1.6f, hy - r * 0.6f)
        .quad(hx - r * 0.4f, hy - r * 1.3f, hx + r * 0.6f, hy - r);
    shape(crest, Paint(trim));
    glowSlit(hx + r * 0.05f, hy - r * 0.1f, hx + r, hy - r * 0.2f, visor);
  }
}

void drawPauldron(const Fighter& f, float x, float y) {
  Col armor = hex(f.def->armor);
  float r = f.h() * 0.085f * f.def->bulk;
  if (f.def->id == HROKA) {
    for (int i = 0; i < 5; i++) D::circle(x - r + i * r * 0.5f, y + r * 0.6f, r * 0.42f, hex(0x5b4632));
  }
  Path p;
  p.ellipse(x, y, r * 1.15f, r * 0.95f, -0.2f, PI * 0.95f, PI * 2.15f, 16);
  shape(p, Paint::radial({x + r * 0.3f, y - r * 0.4f}, r * 1.3f, shade(armor, 0.45f), shade(armor, -0.4f)));
  Path rim;
  rim.ellipse(x, y, r, r * 0.8f, -0.2f, PI * 1.05f, PI * 1.95f, 12);
  D::stroke(rim, 2, hex(f.def->trim));
}
}  // namespace Parts
