#include "fighter.h"
#include <algorithm>
#include <cmath>
#include "actions.h"
#include "combat.h"
#include "game.h"

namespace {
constexpr float GRAV = 0.85f, MAX_FALL = 15, FAST_FALL = 21;
}

Fighter::Fighter(const CharDef* d, int i, float sx, float sy, Col tm, const std::string& tg, int st)
    : def(d), idx(i), spawnX(sx), spawnY(sy), team(tm), tag(tg), stocks(st) {
  respawn(true);
}

void Fighter::respawn(bool initial) {
  x = spawnX; y = spawnY; vx = vy = 0;
  facing = spawnX <= 0 ? 1 : -1;
  onGround = false; jumps = def->jumps; airDash = true; fastfall = false;
  state = St::Normal; t = 0; hasAtk = false; stun = 0; stunKb = 0;
  stance = MID; guard = false;
  stamina = 100; exhausted = false; stamDelay = 0;
  invuln = initial ? 0 : 120;
  for (int& b : buf) b = 0;
  dropT = 0; chain = 0;
  grabTarget = nullptr; grabT = 0; grabDir = 0; grabbedBy = nullptr;
  dodge = DodgeInfo(); platform = nullptr;
  damage = 0;
  anim.hasCape = false; anim.trail.clear();
}

bool Fighter::isInvuln() const {
  if (invuln > 0) return true;
  return state == St::Dodge && t >= dodge.i0 && t <= dodge.i1;
}

void Fighter::emit(Ev e, const EvData& d) { if (game) game->event(e, *this, d); }

void Fighter::spend(float n) {
  stamina -= n; stamDelay = 55;
  if (stamina <= 0) {
    stamina = 0;
    if (!exhausted) { exhausted = true; emit(Ev::Exhaust); }
  }
}

void Fighter::regen() {
  if (stamDelay > 0) { stamDelay--; return; }
  if (state == St::Attack) return;
  stamina = std::min(100.f, stamina + (exhausted ? 0.7f : 0.55f));
  if (exhausted && stamina >= 60) exhausted = false;
}

bool Fighter::canStance() const {
  if (state == St::Normal || state == St::Blockstun || state == St::Dodge) return true;
  return state == St::Attack && hasAtk && t >= atk.windup + atk.active;
}

// Called every tick, even during hitstop, so presses are never lost.
void Fighter::feed(const Intent& in) {
  inp = in;
  if (in.jump) buf[B_JUMP] = 8;
  if (in.light) buf[B_LIGHT] = 8;
  if (in.heavy) buf[B_HEAVY] = 8;
  if (in.dodge) buf[B_DODGE] = 8;
  if (in.gb) buf[B_GB] = 8;
}

void Fighter::update(Game& g) {
  Fighter* opp = g.opponentOf(this);
  t++; anim.t++;
  if (invuln > 0) invuln--;
  if (dropT > 0) dropT--;
  if (state == St::Dead) {
    if (t >= 75 && stocks > 0) { respawn(false); emit(Ev::Respawn); }
    return;
  }
  if (inp.stance >= 0 && canStance()) stance = inp.stance;
  guard = inp.guard && (state == St::Normal || state == St::Blockstun);
  regen();

  switch (state) {
    case St::Normal: updNormal(opp); break;
    case St::Attack: Actions::updAttack(*this, inp, opp); break;
    case St::Dodge: Actions::updDodge(*this); break;
    case St::GB: Actions::updGB(*this, opp); break;
    case St::Grabbing: Actions::updGrabbing(*this, inp); break;
    case St::Grabbed: Actions::updGrabbed(*this); break;
    case St::Hitstun: {
      bool launched = stunKb >= Combat::LAUNCH_KB && !onGround;
      vx *= onGround ? 0.86f : launched ? 0.988f : 0.975f;  // launched: low drag, real flight
      vx += inp.mx * (launched ? 0.06f : 0.12f);           // a little directional influence
      if (launched) vy *= 0.995f;
      if (t >= stun) setState(St::Normal);
      break;
    }
    case St::Blockstun:
      vx *= 0.85f;
      if (buf[B_HEAVY] && opp && Combat::tryParry(*this, opp)) { buf[B_HEAVY] = 0; break; }
      if (t >= stun) setState(St::Normal);
      break;
    case St::Stagger:
    case St::Parry:
      vx *= onGround ? 0.85f : 0.96f;
      if (t >= stun) setState(St::Normal);
      break;
    default: break;
  }
  if (state != St::Grabbed) physics(g.stage);
  for (int& b : buf) if (b > 0) b--;
}

void Fighter::updNormal(Fighter* opp) {
  const CharDef& d = *def;
  float exh = exhausted ? 0.72f : 1.f;
  if (guard && opp && opp->alive()) facing = opp->x >= x ? 1 : -1;
  else if (onGround && std::fabs(inp.mx) > 0.3f) facing = (int)signf(inp.mx);

  if (onGround) {
    float target = inp.mx * d.speed * (guard ? 0.42f : 1.f) * exh;
    float sv = vx != 0 ? signf(vx) : signf(target);
    bool speeding = std::fabs(target) > std::fabs(vx) && signf(target) == sv;
    vx = approach(vx, target, speeding ? d.accel : 1.9f);
    if (inp.downP && platform && platform->soft) {
      dropT = 14; onGround = false; y += 2; buf[B_JUMP] = 0;
    }
  } else {
    float maxA = d.airSpeed * exh;
    if (std::fabs(vx) > maxA) vx = approach(vx * 0.98f, inp.mx * maxA, 0.3f);
    else vx = approach(vx, inp.mx * maxA, 0.55f);
    if (inp.my > 0.7f && vy > -1) fastfall = true;
  }

  if (buf[B_JUMP] && !guard) {
    if (onGround) {
      vy = -d.jumpV; onGround = false; jumps = d.jumps - 1;
      buf[B_JUMP] = 0; fastfall = false;
      EvData e; e.ground = true; emit(Ev::Jump, e);
    } else if (jumps > 0) {
      vy = -d.jumpV * 0.9f; jumps--; buf[B_JUMP] = 0; fastfall = false;
      if (std::fabs(inp.mx) > 0.3f) vx = inp.mx * d.airSpeed;
      emit(Ev::Jump);
    }
  }

  if (buf[B_GB]) { buf[B_GB] = 0; Actions::startGB(*this); return; }
  if (buf[B_DODGE]) { buf[B_DODGE] = 0; if (Actions::startDodge(*this, inp, opp)) return; }
  if (buf[B_HEAVY]) {
    buf[B_HEAVY] = 0;
    if (opp && Combat::tryParry(*this, opp)) return;
    Actions::startAttack(*this, true, inp, opp);
    return;
  }
  if (buf[B_LIGHT]) { buf[B_LIGHT] = 0; Actions::startAttack(*this, false, inp, opp); }
}

void Fighter::physics(const Stage& s) {
  const St st = state;
  const Plat& g = s.ground;
  float grav = GRAV;
  if (st == St::Hitstun) grav = GRAV * 0.55f;
  if (st == St::Dodge && dodge.air && t < 12) grav = 0;
  bool wasGround = onGround;
  if (!onGround) {
    vy += grav;
    if (fastfall && st == St::Normal) vy = std::max(vy, FAST_FALL);
    float cap = st == St::Hitstun ? 24 : fastfall ? FAST_FALL : MAX_FALL;
    if (vy > cap) vy = cap;
  }
  float px = x, py = y;
  x += vx;
  // Solid main platform blocks from the sides.
  if (y > g.y + 1 && y - h() < g.y + g.h && x + 18 > g.x && x - 18 < g.x + g.w) {
    x = px < g.x + g.w / 2 ? g.x - 18 : g.x + g.w + 18;
    vx = st == St::Hitstun ? -vx * 0.4f : 0;
  }
  y += vy;
  onGround = false; platform = nullptr;
  if (vy >= 0) {
    for (const Plat& p : s.plats) {
      if (p.soft && dropT > 0) continue;
      if (x > p.x - 10 && x < p.x + p.w + 10 && py <= p.y + 0.5f && y >= p.y) {
        y = p.y; platform = &p; onGround = true; break;
      }
    }
  } else if (y - h() < g.y + g.h && py - h() >= g.y + g.h - 1 && x + 18 > g.x && x - 18 < g.x + g.w) {
    y = g.y + g.h + h(); vy = 0;  // bonk the underside
  }
  if (onGround && !wasGround) land(st);
  if (onGround) vy = 0;
}

void Fighter::land(St st) {
  jumps = def->jumps; airDash = true; fastfall = false;
  if (st == St::Hitstun && vy > 9) {
    vy = -vy * 0.45f; onGround = false;
    emit(Ev::GroundBounce);
    return;
  }
  if (vy > 3) { EvData e; e.v = vy; emit(Ev::Land, e); }
}
