#include "combat.h"
#include <algorithm>
#include <cmath>
#include "game.h"

namespace {
const float ANG[3] = {62, 36, 18};  // launch angle per direction (high, mid, low)
}

namespace Combat {
float knockback(float base, float growth, float pct, float weight) {
  float kb = base + pct * growth * 1.2f * (1 + pct / 100.f) / weight;
  return std::min(kb, 80.f);
}

Rect hitbox(const Fighter& f) {
  const Attack& a = f.atk;
  float r = f.def->reach, h = f.h();
  float x0 = 6, x1 = r, y0, y1;
  if (a.dir == HIGH) { x0 = -12; y0 = -h * 1.45f; y1 = -h * 0.5f; }
  else if (a.dir == MID) { x0 = -4; y0 = -h * 0.95f; y1 = -h * 0.28f; }
  else if (a.air) { x0 = -24; x1 = r * 0.85f; y0 = -h * 0.45f; y1 = h * 0.45f; }
  else { y0 = -h * 0.55f; y1 = h * 0.05f; }
  float xa = f.x + f.facing * x0, xb = f.x + f.facing * x1;
  return {std::min(xa, xb), f.y + y0, std::fabs(xb - xa), y1 - y0};
}

void check(Game& g) {
  for (Fighter& f : g.fighters) {
    if (f.state != St::Attack || !f.hasAtk || f.atk.hit || f.atk.phase != 1) continue;
    Rect hb = hitbox(f);
    for (Fighter& o : g.fighters) {
      if (&o == &f || !o.alive() || o.isInvuln() || o.state == St::Grabbed) continue;
      if (overlap(hb, o.hurtbox())) { resolve(f, o, g); break; }
    }
  }
}

void resolve(Fighter& att, Fighter& def, Game& g) {
  Attack& a = att.atk;
  const AtkData& d = *a.data;
  bool heavy = a.heavy;
  a.hit = true;
  bool facingOk = (att.x - def.x) * def.facing >= -8;
  float cy = def.y - def.h() * (a.dir == HIGH ? 0.85f : a.dir == MID ? 0.6f : 0.3f);
  float cx = (att.x + def.x) / 2;

  if (def.guard && def.stance == a.dir && facingOk) {
    def.setState(St::Blockstun);
    def.stun = heavy ? 18 : 12;
    def.vx = -def.facing * (heavy ? 7.f : 4.f);
    att.vx -= att.facing * 2.5f;
    def.spend(heavy ? 7 : 4);
    if (heavy) def.damage += 2;
    def.stats.blocks++;
    EvData e; e.att = &att; e.heavy = heavy; e.x = cx; e.y = cy;
    g.event(Ev::Block, def, e);
    g.hitstop(heavy ? 7 : 4);
    return;
  }

  float dmg = d.dmg * (def.exhausted ? 1.15f : 1.f);
  def.damage += dmg;
  att.stats.dealt += dmg;
  float kb = knockback(d.base, d.growth, def.damage, def.def->weight);
  float ang = ANG[a.dir];
  if (a.air && a.dir == LOW) ang = -50;  // spike
  if (a.air && a.dir == HIGH) ang = 72;
  int dirX = att.facing;
  launch(def, kb, ang, (float)dirX);
  EvData e; e.att = &att; e.kb = kb; e.heavy = heavy; e.x = def.x - dirX * 6.f; e.y = cy; e.dir = a.dir;
  g.event(Ev::Hit, def, e);
  g.hitstop(std::min(20, (int)std::lround(heavy ? 6 + kb * 0.25f : 3 + kb * 0.1f)));
}

void launch(Fighter& f, float kb, float angDeg, float dirX) {
  if (f.grabTarget) {
    Fighter* tg = f.grabTarget;
    if (tg->state == St::Grabbed) { tg->setState(St::Normal); tg->grabbedBy = nullptr; }
    f.grabTarget = nullptr;
  }
  float r = angDeg * PI / 180.f;
  f.vx = std::cos(r) * kb * dirX;
  f.vy = -std::sin(r) * kb;
  f.onGround = false; f.hasAtk = false; f.chain = 0; f.fastfall = false; f.grabbedBy = nullptr;
  f.stun = std::min(75, (int)std::lround(10 + kb * 1.9f));
  f.stunKb = kb;
  f.setState(St::Hitstun);
  f.anim.flash = 6; f.anim.dmgShake = 14;
  if (dirX != 0) f.facing = dirX > 0 ? -1 : 1;
}

// Heavy pressed in the matching stance just before an enemy attack lands.
bool tryParry(Fighter& def, Fighter* att) {
  if (!att || att->state != St::Attack || !att->hasAtk) return false;
  const Attack& a = att->atk;
  if (att->t >= a.windup) return false;
  int left = a.windup - att->t, win = a.heavy ? 13 : 9;
  if (left > win || def.stance != a.dir) return false;
  if (std::fabs(att->x - def.x) > att->def->reach + 80 || std::fabs(att->y - def.y) > 160) return false;

  bool heavy = a.heavy;
  att->hasAtk = false; att->chain = 0;
  att->setState(St::Stagger); att->stun = heavy ? 48 : 36;
  att->spend(20);
  att->vx = -att->facing * 5.f;
  def.facing = att->x >= def.x ? 1 : -1;
  def.setState(St::Parry); def.stun = 12; def.vx = 0;
  def.stats.parries++;
  EvData e; e.att = att; e.x = (att->x + def.x) / 2; e.y = def.y - def.h() * 0.7f;
  def.game->event(Ev::Parry, def, e);
  def.game->hitstop(16);
  return true;
}

void tryGrab(Fighter& att, Fighter* def) {
  Game& g = *att.game;
  if (!def || !def->alive() || def->isInvuln() || def->state == St::Grabbed) return;
  float dx = (def->x - att.x) * att.facing, dy = std::fabs(def->y - att.y);
  if (dx < -12 || dx > 84 || dy > 70) return;
  if (def->state == St::Attack && def->hasAtk && def->atk.phase != 2) {
    att.setState(St::Stagger); att.stun = 24; att.vx = -att.facing * 4.f;
    g.event(Ev::Bounce, att, EvData());
    return;
  }
  if (def->state == St::GB && def->t <= 12) { techGrab(att, *def); return; }
  def->hasAtk = false; def->chain = 0;
  def->setState(St::Grabbed); def->grabbedBy = &att; def->vx = 0; def->vy = 0;
  att.setState(St::Grabbing);
  att.grabTarget = def; att.grabT = 0; att.grabDir = 0;
  att.stats.gbs++;
  EvData e; e.att = &att;
  g.event(Ev::Grab, *def, e);
}

void techGrab(Fighter& att, Fighter& def) {
  att.grabTarget = nullptr; def.grabbedBy = nullptr;
  att.setState(St::Stagger); att.stun = 14;
  def.setState(St::Stagger); def.stun = 10;
  float s = signf(def.x - att.x);
  if (s == 0) s = (float)att.facing;
  att.vx = -s * 8; def.vx = s * 8;
  EvData e; e.att = &att;
  att.game->event(Ev::Tech, def, e);
}

void throwTarget(Fighter& att, Fighter& def, int dir) {
  bool ex = def.exhausted;
  att.grabTarget = nullptr; def.grabbedBy = nullptr;
  def.damage += ex ? 9 : 5;
  float kb = knockback(ex ? 8 : 5.5f, ex ? 0.07f : 0.046f, def.damage, def.def->weight);
  launch(def, kb, 38, (float)dir);
  if (ex) def.stun += 12;
  att.setState(St::Normal);
  att.facing = dir;
  EvData e; e.att = &att; e.kb = kb;
  att.game->event(Ev::Throw, def, e);
  att.game->hitstop(6);
}
}  // namespace Combat
