// Helmets, one per champion. Local space: +x faces forward, (hx, hy) is the head center.
#include <cmath>
#include "parts.h"
#include "parts_util.h"

using namespace PartsUtil;

namespace {
void aldric(const Fighter& f, float hx, float hy, float r) {
  const CharDef& d = *f.def;
  float s = std::sin(f.anim.t * 0.07f) * 2;
  Path plume;
  plume.move(hx - 2, hy - r * 1.05f)
      .cubic(hx - r * 2.2f, hy - r * 1.6f, hx - r * 2.8f, hy + s, hx - r * 2.4f, hy + r * 0.9f + s)
      .quad(hx - r * 1.4f, hy - r * 0.2f, hx - r * 0.4f, hy - r * 0.5f);
  shape(plume, Paint(hex(d.cloth)));
  Path helm = D::roundRectPath(hx - r, hy - r * 1.1f, r * 2, r * 2.2f, r * 0.55f);
  shape(helm, helmFill(f, r, hy));
  D::line(hx + r * 0.55f, hy - r * 1.05f, hx + r * 0.55f, hy + r, 2, hex(d.trim), false);
  glowSlit(hx - r * 0.1f, hy - r * 0.15f, hx + r * 0.95f, hy - r * 0.15f, hex(d.visor));
}

void hroka(const Fighter& f, float hx, float hy, float r) {
  Col visor = hex(f.def->visor);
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
}

void isolde(const Fighter& f, float hx, float hy, float r) {
  Path helm;
  helm.move(hx + r * 1.05f, hy + r * 0.2f)
      .quad(hx + r * 1.1f, hy - r * 1.2f, hx - r * 0.2f, hy - r * 1.15f)
      .quad(hx - r * 1.4f, hy - r, hx - r * 2.1f, hy + r * 0.75f)
      .line(hx - r * 0.6f, hy + r * 0.4f).line(hx - r * 0.5f, hy + r).line(hx + r * 0.95f, hy + r * 0.95f);
  shape(helm, helmFill(f, r, hy));
  Path crest;
  crest.move(hx + r * 0.6f, hy - r).quad(hx - r * 0.4f, hy - r * 2, hx - r * 1.6f, hy - r * 0.6f)
      .quad(hx - r * 0.4f, hy - r * 1.3f, hx + r * 0.6f, hy - r);
  shape(crest, Paint(hex(f.def->trim)));
  glowSlit(hx + r * 0.05f, hy - r * 0.1f, hx + r, hy - r * 0.2f, hex(f.def->visor));
}

// Flat-topped great helm with a bronze brow band and a cross-shaped visor.
void korvan(const Fighter& f, float hx, float hy, float r) {
  Col trim = hex(f.def->trim), visor = hex(f.def->visor);
  Path helm;
  helm.move(hx - r * 1.1f, hy - r * 1.05f).line(hx + r * 1.05f, hy - r * 1.15f)
      .line(hx + r * 1.2f, hy + r * 1.05f).line(hx - r * 1.15f, hy + r * 1.1f);
  shape(helm, helmFill(f, r * 1.1f, hy), 2.6f);
  D::rect(hx - r * 1.1f, hy - r * 0.62f, r * 2.28f, r * 0.3f, trim);
  for (float k : {-0.6f, 0.f, 0.6f}) D::circle(hx + k * r, hy + r * 0.75f, r * 0.09f, shade(trim, -0.2f));
  Path ridge;
  ridge.move(hx - r * 0.7f, hy - r * 1.08f).line(hx - r * 0.2f, hy - r * 1.55f).line(hx + r * 0.5f, hy - r * 1.12f);
  shape(ridge, Paint(hex(f.def->dark)), 2);
  glowSlit(hx + r * 0.1f, hy - r * 0.05f, hx + r * 1.1f, hy - r * 0.05f, visor, 2.6f);
  glowSlit(hx + r * 0.7f, hy - r * 0.35f, hx + r * 0.7f, hy + r * 0.5f, visor, 1.8f);
}

// Deep hood with a beaked raven mask and a single burning eye.
void sable(const Fighter& f, float hx, float hy, float r) {
  Col cloth = hex(f.def->cloth), visor = hex(f.def->visor);
  float sway = std::sin(f.anim.t * 0.09f) * 1.5f;
  Path hood;
  hood.move(hx + r * 0.9f, hy - r * 0.4f)
      .quad(hx + r * 0.6f, hy - r * 1.4f, hx - r * 0.5f, hy - r * 1.2f)
      .quad(hx - r * 1.6f, hy - r * 0.9f, hx - r * 2.2f + sway, hy + r * 0.2f)
      .line(hx - r * 1.1f, hy + r * 0.5f).line(hx - r * 0.9f, hy + r * 1.2f).line(hx + r * 0.2f, hy + r * 1.1f);
  shape(hood, Paint::linear({0, hy - r}, {0, hy + r}, shade(cloth, 0.25f), shade(cloth, -0.4f)));
  Path mask;
  mask.move(hx - r * 0.1f, hy - r * 0.6f).quad(hx + r * 0.7f, hy - r * 0.7f, hx + r * 1.0f, hy - r * 0.2f)
      .line(hx + r * 2.0f, hy + r * 0.35f).line(hx + r * 0.8f, hy + r * 0.55f).quad(hx + r * 0.2f, hy + r * 0.8f, hx - r * 0.2f, hy + r * 0.4f);
  shape(mask, helmFill(f, r, hy));
  D::line(hx + r * 0.9f, hy + r * 0.25f, hx + r * 1.85f, hy + r * 0.38f, 1.2f, withA(BLACK, 0.45f), false);
  D::save(); D::additive(true);
  D::radial(hx + r * 0.45f, hy - r * 0.2f, r * 0.9f, withA(visor, 0.45f), withA(visor, 0));
  D::restore();
  D::circle(hx + r * 0.45f, hy - r * 0.2f, r * 0.16f, visor);
}

// Rounded helm with swept-back silver wings and a T visor.
void eira(const Fighter& f, float hx, float hy, float r) {
  Col trim = hex(f.def->trim), visor = hex(f.def->visor);
  float flap = std::sin(f.anim.t * 0.06f) * 0.08f;
  for (int k = 0; k < 2; k++) {
    float ox = hx - r * (0.5f + k * 0.25f), oy = hy - r * (0.6f - k * 0.1f), sc = 1 - k * 0.2f;
    Path w;
    w.move(ox, oy).quad(ox - r * 1.2f * sc, oy - r * (1.6f + flap) * sc, ox - r * 2.3f * sc, oy - r * (1.9f + flap) * sc)
        .quad(ox - r * 1.6f * sc, oy - r * 1.0f * sc, ox - r * 1.9f * sc, oy - r * 0.5f * sc)
        .quad(ox - r * 0.9f * sc, oy - r * 0.6f * sc, ox, oy + r * 0.3f);
    shape(w, Paint::linear({ox, 0}, {ox - r * 2, 0}, hex(0xf4f6ff), shade(trim, -0.1f)), 1.8f);
  }
  Path helm;
  helm.arc(hx, hy - r * 0.05f, r * 1.05f, PI, TAU, 14).line(hx + r * 1.05f, hy + r).line(hx - r * 1.05f, hy + r);
  shape(helm, helmFill(f, r, hy));
  D::line(hx - r, hy - r * 0.45f, hx + r, hy - r * 0.45f, 2.2f, trim, false);
  glowSlit(hx + r * 0.05f, hy - r * 0.15f, hx + r, hy - r * 0.15f, visor);
  glowSlit(hx + r * 0.55f, hy - r * 0.15f, hx + r * 0.55f, hy + r * 0.6f, visor, 1.6f);
}

// Lion-maned helm: a ring of mane tufts, a three-point sun crown and twin eyes.
void okaru(const Fighter& f, float hx, float hy, float r) {
  Col trim = hex(f.def->trim), visor = hex(f.def->visor), mane = hex(0xc0702a);
  float sway = std::sin(f.anim.t * 0.08f) * 0.06f;
  for (int i = 0; i < 12; i++) {  // around the back of the head, from the jaw to the brow
    float a = PI * 0.5f + i * (PI * 1.3f / 11) + sway, c = std::cos(a), s = std::sin(a);
    float len = (i % 2 ? 2.2f : 2.6f) * r;
    Path tuft;
    tuft.move(hx + c * r * 0.6f - s * r * 0.6f, hy + s * r * 0.6f + c * r * 0.6f)
        .quad(hx + c * len * 0.8f - s * r * 0.3f, hy + s * len * 0.8f + c * r * 0.3f, hx + c * len, hy + s * len)
        .line(hx + c * r * 0.6f + s * r * 0.6f, hy + s * r * 0.6f - c * r * 0.6f);
    shape(tuft, Paint(i % 2 ? shade(mane, -0.25f) : mane));
  }
  Path helm = D::roundRectPath(hx - r, hy - r * 1.05f, r * 2.05f, r * 2.1f, r * 0.6f);
  shape(helm, helmFill(f, r, hy));
  Path crown;
  crown.move(hx - r * 0.85f, hy - r * 0.95f).line(hx - r * 0.75f, hy - r * 1.75f).line(hx - r * 0.3f, hy - r * 1.25f)
      .line(hx + r * 0.1f, hy - r * 1.95f).line(hx + r * 0.5f, hy - r * 1.25f).line(hx + r * 0.95f, hy - r * 1.75f)
      .line(hx + r * 1.0f, hy - r * 0.95f);
  shape(crown, Paint::linear({0, hy - r * 1.9f}, {0, hy - r}, shade(trim, 0.3f), shade(trim, -0.25f)));
  D::circle(hx + r * 0.1f, hy - r * 1.3f, r * 0.13f, visor);
  D::line(hx + r * 0.55f, hy + r * 0.25f, hx + r * 0.55f, hy + r * 0.85f, 1.6f, withA(BLACK, 0.4f), false);
  glowSlit(hx + r * 0.12f, hy - r * 0.1f, hx + r * 0.42f, hy - r * 0.1f, visor);
  glowSlit(hx + r * 0.65f, hy - r * 0.1f, hx + r * 0.95f, hy - r * 0.1f, visor);
}

// Rounded gold helm before a slowly turning halo of sun rays.
void vespera(const Fighter& f, float hx, float hy, float r) {
  Col trim = hex(f.def->trim), visor = hex(f.def->visor);
  float spin = f.anim.t * 0.01f, cx = hx - r * 0.35f, cy = hy - r * 0.35f;
  D::save(); D::additive(true);
  D::radial(cx, cy, r * 2.4f, withA(trim, 0.35f), withA(trim, 0));
  D::restore();
  for (int i = 0; i < 12; i++) {
    float a = spin + i * TAU / 12, c = std::cos(a), s = std::sin(a), len = (i % 2 ? 1.75f : 2.25f) * r;
    Path ray;
    ray.move(cx + c * r * 0.9f - s * r * 0.18f, cy + s * r * 0.9f + c * r * 0.18f).line(cx + c * len, cy + s * len)
        .line(cx + c * r * 0.9f + s * r * 0.18f, cy + s * r * 0.9f - c * r * 0.18f);
    shape(ray, Paint(i % 2 ? shade(trim, -0.15f) : trim), 1.2f);
  }
  Path helm;
  helm.arc(hx, hy - r * 0.05f, r * 1.02f, PI, TAU, 14).line(hx + r * 1.02f, hy + r * 0.6f)
      .quad(hx + r * 0.9f, hy + r * 1.05f, hx + r * 0.3f, hy + r).line(hx - r * 1.02f, hy + r * 0.95f);
  shape(helm, helmFill(f, r, hy));
  D::line(hx - r * 0.9f, hy - r * 0.5f, hx + r * 0.95f, hy - r * 0.5f, 2, trim, false);
  D::circle(hx + r * 0.55f, hy - r * 0.62f, r * 0.14f, visor);
  glowSlit(hx + r * 0.05f, hy - r * 0.12f, hx + r * 0.98f, hy - r * 0.12f, visor);
}
}  // namespace

namespace Parts {
void drawHead(const Fighter& f, float hx, float hy) {
  float r = f.h() * 0.105f;
  switch (f.def->id) {
    case ALDRIC: aldric(f, hx, hy, r); break;
    case HROKA: hroka(f, hx, hy, r); break;
    case ISOLDE: isolde(f, hx, hy, r); break;
    case KORVAN: korvan(f, hx, hy, r); break;
    case SABLE: sable(f, hx, hy, r); break;
    case EIRA: eira(f, hx, hy, r); break;
    case OKARU: okaru(f, hx, hy, r); break;
    case VESPERA: vespera(f, hx, hy, r); break;
  }
}
}  // namespace Parts
