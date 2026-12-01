#include "actions.h"
#include <algorithm>
#include <cmath>
#include "combat.h"

namespace {
int ATK_ID = 1;
}

namespace Actions {
void startAttack(Fighter& f, bool heavy, const Intent& inp, Fighter* opp) {
  const AtkData& d = heavy ? f.def->heavy : f.def->light;
  float exh = f.exhausted ? 1.3f : 1.f;
  if (f.guard && opp && opp->alive()) f.facing = opp->x >= f.x ? 1 : -1;
  else if (std::fabs(inp.mx) > 0.3f) f.facing = (int)signf(inp.mx);
  int windup = (int)std::lround(d.windup * exh);
  if (!heavy && f.chain > 0) windup = std::max(8, windup - 3);
  Attack a;
  a.id = ATK_ID++; a.heavy = heavy; a.dir = f.stance; a.data = &d;
  a.windup = windup; a.active = d.active; a.recovery = (int)std::lround(d.recovery * exh);
  a.air = !f.onGround;
  f.atk = a; f.hasAtk = true;
  f.spend(d.stam);
  f.setState(St::Attack);
  EvData e; e.heavy = heavy; f.emit(Ev::Windup, e);
}

void updAttack(Fighter& f, const Intent& inp, Fighter* opp) {
  if (!f.hasAtk) { f.setState(St::Normal); return; }
  Attack& a = f.atk;
  int t = f.t, endActive = a.windup + a.active;
  a.phase = t < a.windup ? 0 : t < endActive ? 1 : 2;

  if (f.onGround) {
    f.vx = approach(f.vx, 0, 1.1f);
    if (t == a.windup) f.vx += f.facing * a.data->lunge * 1.7f;
  } else {
    f.vx = approach(f.vx, inp.mx * f.def->airSpeed * 0.6f, 0.3f);
  }
  if (t == a.windup) { EvData e; e.heavy = a.heavy; f.emit(Ev::Swing, e); }

  // Feints: cancel a heavy's windup with dodge, or straight into a guard break.
  if (a.heavy && a.phase == 0 && t < a.windup - 4) {
    if (f.buf[B_DODGE]) {
      f.buf[B_DODGE] = 0; f.spend(8); f.hasAtk = false; f.setState(St::Normal); f.emit(Ev::Feint);
      return;
    }
    if (f.buf[B_GB]) {
      f.buf[B_GB] = 0; f.hasAtk = false; f.emit(Ev::Feint); startGB(f);
      return;
    }
  }
  // Chains: up to three attacks, direction may change between them.
  if (a.phase == 2 && f.chain < 2 && t - endActive >= 3 && (f.buf[B_LIGHT] || f.buf[B_HEAVY])) {
    bool h = f.buf[B_HEAVY] > 0;
    f.buf[B_LIGHT] = f.buf[B_HEAVY] = 0; f.chain++;
    startAttack(f, h, inp, opp);
    return;
  }
  if (t >= endActive + a.recovery) { f.hasAtk = false; f.chain = 0; f.setState(St::Normal); }
}

bool startDodge(Fighter& f, const Intent& inp, const Fighter* opp) {
  DodgeInfo d;
  if (f.onGround) {
    int dir = std::fabs(inp.mx) > 0.3f ? (int)signf(inp.mx) : 0;
    d.air = false; d.dir = dir; d.dur = dir ? 22 : 20; d.i0 = 2; d.i1 = dir ? 14 : 13;
    float speed = 13.5f;  // ~86 px roll
    // Rolling toward a nearby grounded opponent carries you through and ~55 px past them.
    if (dir && opp && opp->alive() && opp->onGround && std::fabs(opp->y - f.y) < 40) {
      float gap = (opp->x - f.x) * dir;
      if (gap > -10 && gap < 170) {
        const float travelPerSpeed = 6.38f;  // sum of the 0.87/frame decay over the roll
        speed = clampf((gap + 55) / travelPerSpeed, 13.5f, 36.f);
        d.i1 = 16;  // stay intangible while passing through their body
      }
    }
    f.vx = dir * speed;
    f.spend(10);
  } else {
    if (!f.airDash) return false;
    float dx = inp.mx, dy = inp.my, m = std::hypot(dx, dy);
    if (m < 0.3f) { dx = 0; dy = 0; } else { dx /= m; dy /= m; }
    f.airDash = false; f.fastfall = false;
    d.air = true; d.dx = dx; d.dy = dy; d.dur = 22; d.i0 = 1; d.i1 = 12;
    f.vx = dx * 15; f.vy = dy * 15;
    f.spend(8);
  }
  f.dodge = d;
  f.setState(St::Dodge);
  EvData e; e.air = d.air; f.emit(Ev::Dodge, e);
  return true;
}

void updDodge(Fighter& f) {
  if (!f.dodge.air) f.vx *= 0.87f;
  else if (f.t >= 12) f.vx *= 0.9f;
  if (f.t >= f.dodge.dur) f.setState(St::Normal);
}

void startGB(Fighter& f) {
  f.spend(10);
  f.setState(St::GB);
  if (f.onGround) f.vx = f.facing * 6.f;
  f.emit(Ev::GBStart);
}

void updGB(Fighter& f, Fighter* opp) {
  f.vx = approach(f.vx, 0, 0.5f);
  if (f.t == 7) Combat::tryGrab(f, opp);
  if (f.state == St::GB && f.t >= 30) f.setState(St::Normal);
}

void updGrabbing(Fighter& f, const Intent& inp) {
  Fighter* tg = f.grabTarget;
  if (!tg || tg->state != St::Grabbed) { f.grabTarget = nullptr; f.setState(St::Normal); return; }
  f.grabT++;
  tg->x = f.x + f.facing * 46.f; tg->y = f.y; tg->vx = 0; tg->vy = 0; tg->facing = -f.facing;
  f.vx = approach(f.vx, 0, 1);
  if (std::fabs(inp.mx) > 0.5f) f.grabDir = (int)signf(inp.mx);
  if (f.grabT >= 26 || (f.grabT > 14 && (f.buf[B_LIGHT] || f.buf[B_HEAVY]))) {
    f.buf[B_LIGHT] = f.buf[B_HEAVY] = 0;
    Combat::throwTarget(f, *tg, f.grabDir ? f.grabDir : f.facing);
  }
}

void updGrabbed(Fighter& f) {
  // Counter-guard-break window.
  if (f.t <= 14 && f.buf[B_GB] && f.grabbedBy) {
    f.buf[B_GB] = 0;
    Combat::techGrab(*f.grabbedBy, f);
  }
}
}  // namespace Actions
