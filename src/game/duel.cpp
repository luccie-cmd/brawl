#include "duel.h"
#include <algorithm>
#include <cmath>
#include "combat.h"
#include "game.h"

namespace {
void stagger(Fighter& f, int frames, float push) {
  f.hasAtk = 0; f.dashT = 0;
  f.setState(St::Stagger);
  f.stun = frames;
  f.vx = push;
}

void clash(Fighter& f, Ev ev, Fighter& att) {
  EvData e;
  e.att = &att; e.x = (f.x + att.x) / 2; e.y = f.y - f.h() * 0.65f;
  f.emit(ev, e);
}

void tech(Fighter& a, Fighter& b) {
  float s = b.x >= a.x ? 1.f : -1.f;
  stagger(a, 16, -s * 8);
  stagger(b, 12, s * 8);
  clash(b, Ev::Tech, a);
}
}  // namespace

namespace Duel {
int zoneOf(const Move& m) { return m.pose == HIGH || m.pose == DOWN ? HIGH : m.pose == MID ? MID : LOW; }
int parryWindow(const Fighter& att) { return att.heavyAtk() ? 13 : 9; }

void separate(Fighter& a, Fighter& b, const Stage& s) {
  constexpr float GAP = 56, PUSH = 3;
  auto solid = [](const Fighter& f) { return f.onGround && f.plat >= 0 && f.dashT == 0 && f.state != St::Dodge && f.state != St::Grabbed &&
                                             f.state != St::Grabbing && f.alive(); };
  if (!solid(a) || !solid(b) || a.plat != b.plat || std::fabs(a.x - b.x) >= GAP) return;
  float push = std::min(PUSH, (GAP - std::fabs(a.x - b.x)) / 2) * (a.x <= b.x ? 1.f : -1.f);
  const Plat& p = s.plats[a.plat];  // never over the edge
  if (a.x - push > p.x && a.x - push < p.x + p.w) a.x -= push;
  if (b.x + push > p.x && b.x + push < p.x + p.w) b.x += push;
}

void updGuard(Fighter& f, const Fighter& opp) {
  f.guard = f.inp.guard && f.onGround && (f.state == St::Normal || f.state == St::Blockstun);
  if (!f.guard) return;
  f.stance = f.inp.my < -0.5f ? HIGH : f.inp.my > 0.5f ? LOW : MID;
  f.dashT = 0;
  if (opp.alive()) f.facing = opp.x >= f.x ? 1 : -1;
}

bool block(Game& g, Fighter& att, Fighter& def) {
  if (!def.guard || def.stance != zoneOf(att.move()) || (att.x - def.x) * def.facing < -8) return false;
  bool heavy = att.heavyAtk();
  att.atk.hit = Attack::BLOCKED;
  def.setState(St::Blockstun);
  def.stun = heavy ? 18 : 11;
  def.vx = -def.facing * (heavy ? 8.f : 5.f);
  if (heavy) def.damage += 2;
  def.blocks++;
  EvData e;
  e.att = &att; e.heavy = heavy; e.x = (att.x + def.x) / 2; e.y = def.y - def.h() * 0.6f;
  g.event(Ev::Block, def, e);
  g.hitstop(heavy ? 7 : 4);
  return true;
}

// Heavy, while guarding the right way, just before the attack lands.
bool tryParry(Fighter& f, Fighter& att) {
  if (!f.guard || att.state != St::Attack || !att.hasAtk) return false;
  int left = att.startup() - att.t;
  if (left <= 0 || left > parryWindow(att) || f.stance != zoneOf(att.move())) return false;
  if (std::fabs(att.x - f.x) > 230 || std::fabs(att.y - f.y) > 160) return false;
  stagger(att, att.heavyAtk() ? 46 : 36, -att.facing * 5.f);
  f.setState(St::Flourish);
  f.stun = 10; f.vx = 0;
  f.parries++;
  clash(f, Ev::Parry, att);
  f.game->hitstop(14);
  return true;
}

bool startBreakOrSwap(Fighter& f) {
  if (!f.onGround) return false;
  if (f.guard || f.inp.my < 0.5f) { startBreak(f); return true; }
  f.weapon = f.def->weapons[f.weapon == f.def->weapons[0]];
  f.setState(St::Flourish);
  f.stun = 14;
  f.emit(Ev::Swap);
  return true;
}

void startBreak(Fighter& f) {
  f.hasAtk = 0; f.dashT = 0;
  f.setState(St::Break);
  f.vx = f.facing * 8.f;
  f.emit(Ev::BreakStart);
}

void updBreak(Fighter& f, Fighter& o) {
  f.vx = approach(f.vx, 0, 0.5f);
  if (f.t >= GB_END) { f.setState(St::Normal); return; }
  if (f.t != GB_HIT || !o.alive() || o.isInvuln() || o.state == St::Hitstun) return;
  float dx = (o.x - f.x) * f.facing;
  if (dx < -12 || dx > 88 || std::fabs(o.y - f.y) > 60) return;
  if (o.state == St::Attack && o.t < o.startup() + o.move().active) {  // attacks beat guard breaks
    stagger(f, 22, -f.facing * 4.f);
    clash(f, Ev::Bounce, o);
    return;
  }
  if (o.state == St::Break) { tech(f, o); return; }
  o.hasAtk = 0; o.guard = 0; o.dashT = 0; o.vx = o.vy = 0;
  o.buf[B_BREAK] = 0;  // countering takes a press after the grab
  o.setState(St::Grabbed);
  f.setState(St::Grabbing);
  clash(o, Ev::Grab, f);
}

void updGrabbing(Fighter& f, Fighter& o) {
  if (o.state != St::Grabbed) { f.setState(St::Normal); return; }
  f.vx = approach(f.vx, 0, 1);
  o.x = f.x + f.facing * 46.f; o.y = f.y; o.vx = o.vy = 0; o.facing = -f.facing;
  bool press = f.buf[B_LIGHT] || f.buf[B_HEAVY];
  if (f.t < 28 && !(f.t > TECH_WINDOW && press)) return;
  f.buf[B_LIGHT] = f.buf[B_HEAVY] = 0;
  int dir = std::fabs(f.inp.mx) > 0.3f ? (f.inp.mx > 0 ? 1 : -1) : f.facing;
  f.comboUsed = 0;
  f.facing = dir;
  f.setState(St::Normal);
  Combat::strike(*f.game, f, o, 6, 8, 0.045f, 42, 24, dir, -f.h() * 0.5f, MID, true);
}

void updGrabbed(Fighter& f, Fighter& o) {
  if (o.state != St::Grabbing) f.setState(St::Normal);
  else if (f.t <= TECH_WINDOW && f.buf[B_BREAK]) { f.buf[B_BREAK] = 0; tech(o, f); }
}
}  // namespace Duel
