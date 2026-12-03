#include "actions.h"
#include <cmath>
#include "duel.h"

namespace Actions {
bool canCombo(const Fighter& f) {
  if (f.state != St::Attack || !f.hasAtk || f.atk.hit != Attack::HIT || f.atk.slot > DAIR) return false;
  const Move& m = f.move();
  return f.t >= f.startup() + m.active;
}

bool startAttack(Fighter& f, bool heavy, bool gc, bool combo) {
  const Intent& in = f.inp;
  bool down = in.my > 0.5f, side = std::fabs(in.mx) > 0.3f;
  if (f.guard) { down = f.stance == LOW; side = f.stance == MID; }  // attack from your stance
  int slot;
  if (f.onGround || gc) slot = (heavy ? NSIG : NLIGHT) + (down ? 2 : side ? 1 : 0);
  else if (!heavy) slot = down ? DAIR : side ? SAIR : NAIR;
  else if (down) slot = GPOUND;
  else if (f.recovered) return false;
  else slot = RECOVERY;

  if (combo && (f.comboUsed >> slot & 1)) return false;

  if (!f.guard && std::fabs(in.mx) > 0.1f) f.facing = in.mx > 0 ? 1 : -1;
  if (slot == RECOVERY) f.recovered = 1;
  f.buf[B_LIGHT] = f.buf[B_HEAVY] = 0;
  f.atk = Attack();
  f.atk.id = ++f.atkSeq; f.atk.slot = slot; f.atk.gc = gc && !f.onGround; f.atk.chain = combo;
  f.hasAtk = 1; f.guard = 0; f.dashT = 0; f.fastfall = 0;
  f.setState(St::Attack);
  return true;
}

void updAttack(Fighter& f) {
  const Move& m = f.move();
  Attack& a = f.atk;
  bool air = !f.onGround;
  // Feint: drop a signature early in its windup, or turn it into a guard break.
  if (a.slot >= NSIG && f.t < f.startup() - 5 && (f.buf[B_DODGE] || (f.buf[B_BREAK] && !air))) {
    bool brk = !f.buf[B_DODGE];
    f.buf[B_DODGE] = f.buf[B_BREAK] = 0;
    f.hasAtk = 0; f.setState(St::Normal);
    f.emit(Ev::Feint);
    if (brk) Duel::startBreak(f);
    return;
  }
  // Hold heavy to charge a signature just before it comes out.
  if (a.slot >= NSIG && f.t == f.startup() - 1 && f.inp.heavyHeld && a.charge < Fighter::MAX_CHARGE) { a.charge++; f.t--; }

  if (f.t < f.startup() && air && (a.slot == RECOVERY || a.slot == GPOUND)) { f.vx *= 0.85f; f.vy *= 0.6f; }
  if (!air) f.vx = approach(f.vx, 0, 0.9f);
  else f.vx = approach(f.vx, f.inp.mx * f.def->airSpeed() * 0.8f, 0.35f);

  if (f.t == f.startup()) {
    if (m.vx != 0) f.vx = f.facing * m.vx;
    if (m.vy != 0) { f.vy = m.vy; f.onGround = 0; }
    EvData e; e.heavy = f.heavyAtk(); f.emit(Ev::Swing, e);
  }
  if (a.slot == GPOUND && air && f.t > f.startup() && f.t < f.startup() + m.active) f.vy = m.vy;
  // A light that landed flows into a different attack, a jump or a dodge.
  if (canCombo(f)) {
    if (f.buf[B_HEAVY] && startAttack(f, true, false, true)) return;
    if (f.buf[B_LIGHT] && startAttack(f, false, false, true)) return;
    if (f.buf[B_JUMP] || f.buf[B_DODGE]) { f.hasAtk = 0; f.setState(St::Normal); return; }
  }
  if (f.t >= f.startup() + m.active + f.recoveryOf(m)) { f.hasAtk = 0; f.setState(St::Normal); }
}

bool startDodge(Fighter& f) {
  float dx = f.inp.mx, dy = f.inp.my, m = std::sqrt(dx * dx + dy * dy);
  if (f.onGround && std::fabs(dx) > 0.3f) {  // dash: fighters never collide, so it goes right through
    if (f.dashT > 0) return false;
    f.dashT = 14; f.dashDir = f.facing = dx > 0 ? 1 : -1;
    f.emit(Ev::Dash);
    return true;
  }
  if (f.dodgeCd > 0) return false;
  DodgeInfo d;
  d.air = !f.onGround;
  if (!d.air || m < 0.3f) dx = dy = 0;
  else { dx /= m; dy /= m; }
  d.dx = dx; d.dy = dy;
  d.dur = d.air ? 24 : 21; d.i0 = 1; d.i1 = 15;
  f.vx = dx * 14; f.vy = dy * 14;
  f.fastfall = 0; f.dodgeCd = Fighter::DODGE_CD;
  f.dodge = d;
  f.setState(St::Dodge);
  EvData e; e.air = d.air; f.emit(Ev::Dodge, e);
  return true;
}

void updDodge(Fighter& f) {
  const DodgeInfo& d = f.dodge;
  // Gravity cancel: a spot dodge in the air can turn into any grounded attack.
  if (d.air && d.dx == 0 && d.dy == 0 && f.t >= 5 && f.t < 18 && (f.buf[B_LIGHT] || f.buf[B_HEAVY])) {
    startAttack(f, f.buf[B_HEAVY] > 0, true);
    return;
  }
  if (!d.air) f.vx *= 0.85f;
  else if (f.t >= 12) { f.vx *= 0.9f; f.vy *= 0.9f; }
  if (f.t >= d.dur) f.setState(St::Normal);
}
}  // namespace Actions
