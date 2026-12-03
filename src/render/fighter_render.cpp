#include "fighter_render.h"
#include <algorithm>
#include <cmath>
#include "../gfx/draw.h"
#include "parts.h"
#include "pose.h"
#include "weapons.h"

namespace {
struct IK { float kx, ky, ex, ey; };

IK ik(float ax, float ay, float bx, float by, float l1, float l2, float bend) {
  float dx = bx - ax, dy = by - ay, d = std::hypot(dx, dy);
  float maxd = l1 + l2 - 0.01f;
  if (d > maxd) { float s = maxd / d; dx *= s; dy *= s; d = maxd; bx = ax + dx; by = ay + dy; }
  d = std::fmax(d, 0.001f);
  float a = std::acos(clampf((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1));
  float ang = std::atan2(dy, dx) - a * bend;
  return {ax + std::cos(ang) * l1, ay + std::sin(ang) * l1, bx, by};
}

void limb(float ax, float ay, const IK& L, float w, Col c) {
  Path p;
  p.move(ax, ay).line(L.kx, L.ky).line(L.ex, L.ey);
  D::stroke(p, w + 3.5f, OUTLINE);
  D::stroke(p, w, c);
  D::stroke(p, w * 0.3f, withA(WHITE, 0.16f));  // specular stripe
}

void joint(float x, float y, float r, Col c) {
  D::circle(x, y, r + 1, OUTLINE);
  D::circle(x, y, r, c);
}

void leg(float hx, float hy, const IK& L, float w, Col c, Col boot) {
  limb(hx, hy, L, w, c);
  joint(L.kx, L.ky, w * 0.5f, shade(c, 0.15f));
  D::ellipse(L.ex + 4, L.ey - 3, w * 0.75f + 1, w * 0.42f + 1, 0, OUTLINE);
  D::ellipse(L.ex + 4, L.ey - 3, w * 0.75f, w * 0.42f, 0, boot);
}

void weapon(const Fighter& f, const WPose& w, float cphi) {
  D::save();
  D::translate(w.gx, w.gy);
  D::rotate(w.ang);
  D::scale(cphi, 1);
  Weapons::draw(f.weapon, *f.def, f.anim.glint);
  D::restore();
}
}  // namespace

namespace FR {
void tick(Fighter& f) {
  Anim& A = f.anim;
  if (f.state == St::Normal && f.onGround) A.run += f.vx * f.facing * 0.075f;
  A.spin = f.state == St::Hitstun && f.stunKb > 13 ? A.spin - 0.22f : 0;
  if (A.flash > 0) A.flash--;
  if (A.dmgShake > 0) A.dmgShake--;
  if (f.comboHits > 1) { A.comboN = f.comboHits; A.comboD = f.comboDmg; A.comboT = 75; }
  else if (A.comboT > 0) A.comboT--;
  if (f.hasAtk && A.atkId != f.atk.id) { A.atkId = f.atk.id; A.atkFrom = A.w; A.hasAtkFrom = A.hasW; }
  const Attack& a = f.atk;
  bool attacking = f.state == St::Attack && f.hasAtk;
  const Move& m = f.move();
  A.glint = attacking && a.slot >= NSIG && f.t < m.startup && f.weapon != Weapon::Fists;
  Pose P = PoseSys::compute(f);
  A.pose = P; A.hasPose = true;

  auto& tr = A.trail;
  for (TrailPt& e : tr) e.age++;
  while (!tr.empty() && tr.front().age > 6) tr.erase(tr.begin());
  if (attacking && f.t >= m.startup - 2 && f.t < m.startup + std::min(m.active, 12) + 2) {
    float L = Weapons::len(f.weapon);
    Vec2 tip = PoseSys::weaponPoint(f, P, L), base = PoseSys::weaponPoint(f, P, L * 0.3f);
    tr.push_back({tip.x, tip.y, base.x, base.y, 0, f.heavyAtk()});
  }
  Parts::tickCape(f, P);
}

void draw(const Fighter& f) {
  if (!f.anim.hasPose) return;
  const Pose& P = f.anim.pose;
  const CharDef& d = *f.def;
  const Anim& A = f.anim;
  float h = f.h(), bulk = d.bulk;
  float alpha = P.alpha;
  if (f.state != St::Dodge && f.invuln > 0 && ((f.invuln >> 2) & 1)) alpha *= 0.4f;
  Col armor = hex(d.armor), dk = hex(d.dark);

  D::save();
  if (A.flash > 0) D::setTint(WHITE, 0.8f);
  Parts::drawCape(f, alpha);
  D::translate(f.x, f.y);
  D::scale(f.facing * P.sx, P.sy);
  if (P.rot != 0) { D::translate(0, -h / 2); D::rotate(P.rot); D::translate(0, h / 2); }
  D::setAlpha(D::alpha() * alpha);

  float lw = h * 0.125f * bulk, aw = h * 0.1f * bulk;
  float L1 = h * 0.25f, L2 = h * 0.255f, AL = h * 0.205f;
  IK legB = ik(-4, P.hipY, P.feet[0][0], P.feet[0][1], L1, L2, 1);
  IK legF = ik(5, P.hipY, P.feet[1][0], P.feet[1][1], L1, L2, 1);
  const WPose& w = P.w;
  float cphi = std::cos(w.phi);
  if (std::fabs(cphi) < 0.08f) cphi = cphi < 0 ? -0.08f : 0.08f;
  float wdx = std::cos(w.ang) * cphi, wdy = std::sin(w.ang) * cphi;
  float shY = -h * 0.76f;
  bool fists = f.weapon == Weapon::Fists;
  Vec2 hf(w.gx, w.gy), hb(w.gx - wdx * 11, w.gy - wdy * 11);
  if (fists) hb = {h * 0.1f, -h * 0.62f};  // back hand stays up
  IK armB = ik(-3, shY, hb.x, hb.y, AL, AL, -1);
  IK armF = ik(3, shY, hf.x, hf.y, AL, AL, -1);
  bool behind = cphi < 0;
  Col darkArmor = shade(armor, -0.4f);
  auto upper = [&]() { D::translate(0, P.hipY); D::rotate(P.lean); D::translate(0, -P.hipY); };

  D::save(); upper();
  limb(-3, shY, armB, aw, darkArmor);
  joint(armB.ex, armB.ey, aw * 0.6f, shade(dk, -0.2f));
  if (behind) weapon(f, w, cphi);
  D::restore();

  leg(-4, P.hipY, legB, lw, darkArmor, shade(dk, -0.35f));
  leg(5, P.hipY, legF, lw, armor, dk);

  D::save(); upper();
  Parts::drawTorso(f, P, shY);
  Parts::drawHead(f, h * 0.05f, shY - h * 0.13f);
  if (!behind) weapon(f, w, cphi);
  limb(3, shY, armF, aw, armor);
  joint(armF.ex, armF.ey, aw * 0.62f, dk);
  Parts::drawPauldron(f, 3, shY + 2);
  D::restore();

  D::restore();
  Weapons::drawTrail(f);
}

void preview(const Fighter& f, float x, float y, float s) {
  D::save();
  D::translate(x, y);
  D::scale(s, s);
  draw(f);
  D::restore();
}
}  // namespace FR
