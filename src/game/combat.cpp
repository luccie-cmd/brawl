#include "combat.h"
#include <algorithm>
#include <cmath>
#include "duel.h"
#include "game.h"

namespace Combat {
float knockback(float base, float growth, float pct, float weight) {
  return std::min(base + pct * growth * 1.2f * (1 + pct / 100.f) / weight, 80.f);
}

int hitstun(float kb, int minStun) { return std::max(minStun, std::min(75, (int)(10.5f + kb * 1.7f))); }

Rect hitbox(const Fighter& f, const Move& m, float x, float y, int facing) {
  float s = f.h() / 100.f, xa = x + facing * m.x0, xb = x + facing * m.x1;
  return {std::min(xa, xb), y + m.y0 * s, std::fabs(xb - xa), (m.y1 - m.y0) * s};
}

void check(Game& g) {
  // Find every hit first so simultaneous attacks trade instead of favouring player 1.
  bool landed[2] = {false, false};
  for (int i = 0; i < 2; i++) {
    const Fighter& f = g.fighters[i];
    const Fighter& o = g.fighters[1 - i];
    if (f.state != St::Attack || !f.hasAtk || f.atk.hit) continue;
    const Move& m = f.move();
    if (f.t < f.startup() || f.t >= f.startup() + m.active) continue;
    landed[i] = o.alive() && !o.isInvuln() && overlap(hitbox(f, m, f.x, f.y, f.facing), o.hurtbox());
  }
  const Move* mv[2] = {&g.fighters[0].move(), &g.fighters[1].move()};
  for (int i = 0; i < 2; i++) {
    if (!landed[i]) continue;
    Fighter& f = g.fighters[i];
    Fighter& o = g.fighters[1 - i];
    const Move& m = *mv[i];
    if (Duel::block(g, f, o)) continue;
    f.atk.hit = Attack::HIT;
    float k = f.def->power() * (1 + f.atk.charge * 0.005f);
    // Moves that cover both sides send the target away from the attacker.
    int dir = m.x0 < -60 && (o.x - f.x) * f.facing < 0 ? -f.facing : f.facing;
    bool going = o.comboHits > 0, stale = going && (f.comboUsed >> f.atk.slot & 1);
    f.comboUsed = (going ? f.comboUsed : 0) | 1 << f.atk.slot;
    strike(g, f, o, m.dmg * k, m.base, m.growth * k, m.ang, stale ? 0 : m.stun, dir, (m.y0 + m.y1) / 2, m.pose, f.heavyAtk());
  }
}

void strike(Game& g, Fighter& att, Fighter& def, float dmg, float base, float growth, float ang, int stun, int dirX,
            float hy, int pose, bool heavy) {
  def.damage += dmg;
  att.dealt += dmg;
  att.hits++;
  def.comboDmg = (def.comboHits ? def.comboDmg : 0) + dmg;
  def.comboHits++;
  att.bestCombo = std::max(att.bestCombo, def.comboHits);
  float kb = knockback(base, growth, def.damage, def.def->weight());
  launch(def, kb, ang, (float)dirX, stun);
  def.stun = std::max(8, def.stun - 2 * (def.comboHits - 1));  // long combos get harder to continue
  EvData e;
  e.att = &att; e.kb = kb; e.heavy = heavy; e.dir = pose;
  e.x = def.x - dirX * 6.f; e.y = clampf(att.y + hy, def.y - def.h(), def.y - 10);
  g.event(Ev::Hit, def, e);
  g.hitstop(std::min(16, (int)(heavy ? 5 + kb * 0.22f : 3 + kb * 0.1f)));
}

void launch(Fighter& f, float kb, float angDeg, float dirX, int minStun) {
  float r = angDeg * PI / 180.f;
  f.vx = std::cos(r) * kb * dirX;
  f.vy = -std::sin(r) * kb;
  f.onGround = 0; f.hasAtk = 0; f.guard = 0; f.fastfall = 0; f.dashT = 0;
  f.stun = hitstun(kb, minStun);
  f.stunKb = kb;
  f.setState(St::Hitstun);
  f.anim.flash = 6; f.anim.dmgShake = 14;
  f.facing = dirX > 0 ? -1 : 1;
}
}  // namespace Combat
