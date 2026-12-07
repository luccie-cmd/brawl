#include "fighter.h"
#include <algorithm>
#include <cmath>
#include "actions.h"
#include "combat.h"
#include "duel.h"
#include "game.h"

namespace {
constexpr float GRAV = 0.85f, MAX_FALL = 14, FAST_FALL = 21, JUMP_V = 16.5f, WALL_SLIDE = 3.5f;
}

Fighter::Fighter(const CharDef* d, int i, float sx, float sy, Col tm, const std::string& tg, int st)
    : def(d), idx(i), spawnX(sx), spawnY(sy), team(tm), tag(tg) {
  stocks = st;
  respawn(true);
}

// Back to a clean state, keeping only what lasts for the whole match.
void Fighter::respawn(bool initial) {
  FighterState s;
  s.stocks = stocks; s.atkSeq = atkSeq; s.weapon = initial ? def->weapons[0] : weapon;
  s.dealt = dealt; s.hits = hits; s.kos = kos; s.blocks = blocks; s.parries = parries; s.bestCombo = bestCombo;
  static_cast<FighterState&>(*this) = s;
  x = initial ? spawnX : spawnX * 0.5f;
  y = initial ? spawnY : -430;
  facing = spawnX <= 0 ? 1 : -1;
  jumps = AIR_JUMPS;
  invuln = initial ? 0 : 120;
  anim.hasCape = false; anim.trail.clear();
}

bool Fighter::isInvuln() const {
  return invuln > 0 || (state == St::Dodge && t >= dodge.i0 && t <= dodge.i1);
}

int Fighter::startupOf(int slot, bool chained) const {
  int su = moveFor(*def, weapon, slot).startup;
  if (chained || (slot > DLIGHT && slot < NSIGN)) return su;
  return OPENER + (slot <= DLIGHT ? 3 + su / 2 : su);  // light openers are closer in speed than follow-ups
}

int Fighter::recoveryOf(const Move& m) const {
  return (int)(m.recovery * (1.f - 0.025f * (def->dex - 5)) + 0.5f);
}

void Fighter::emit(Ev e, const EvData& d) { if (game) game->event(e, *this, d); }

// Called every tick, even during hitstop, so presses are never lost.
void Fighter::feed(const Intent& in) {
  inp = in;
  if (in.jump) buf[B_JUMP] = 8;
  if (in.light) buf[B_LIGHT] = 8;
  if (in.heavy) buf[B_HEAVY] = 8;
  if (in.dodge) buf[B_DODGE] = 8;
  if (in.gb) buf[B_BREAK] = 8;
}

void Fighter::update(Game& g) {
  t++; anim.t++;
  if (invuln > 0) invuln--;
  if (dropT > 0) dropT--;
  if (dodgeCd > 0) dodgeCd = std::max(0, dodgeCd - (onGround ? 3 : 1));
  if (state == St::Dead) {
    if (t >= 75 && stocks > 0) { respawn(false); emit(Ev::Respawn); }
    return;
  }
  Fighter& opp = *g.opponentOf(this);
  Duel::updGuard(*this, opp);
  switch (state) {
    case St::Normal: updNormal(g.stage); break;
    case St::Break: Duel::updBreak(*this, opp); break;
    case St::Grabbing: Duel::updGrabbing(*this, opp); break;
    case St::Grabbed: Duel::updGrabbed(*this, opp); break;
    case St::Blockstun:
      if (buf[B_HEAVY] && Duel::tryParry(*this, opp)) { buf[B_HEAVY] = 0; break; }
      [[fallthrough]];
    case St::Stagger:
    case St::Flourish:
      vx *= 0.86f;
      if (t >= stun) setState(St::Normal);
      break;
    case St::Attack: Actions::updAttack(*this); break;
    case St::Dodge: Actions::updDodge(*this); break;
    case St::Hitstun: {
      bool launched = stunKb >= Combat::LAUNCH_KB && !onGround;
      vx *= onGround ? 0.86f : launched ? 0.988f : 0.975f;  // launched: low drag, real flight
      vx += inp.mx * (launched ? 0.06f : 0.12f);            // a little directional influence
      if (launched) vy *= 0.995f;
      if (t >= stun) { setState(St::Normal); comboHits = 0; }  // free to act: the combo is over
      break;
    }
    default: break;
  }
  if (state != St::Grabbed) physics(g.stage);
  for (int32_t& b : buf) if (b > 0) b--;
}

void Fighter::tryJump() {
  if (!buf[B_JUMP]) return;
  if (onGround) {
    buf[B_JUMP] = 0;
    vy = -JUMP_V; onGround = 0; fastfall = 0; jumps = AIR_JUMPS;
    EvData e; e.ground = true; emit(Ev::Jump, e);
  } else if (wall && wallJumps < MAX_WALL_JUMPS) {
    buf[B_JUMP] = 0;
    facing = -wall;
    vx = facing * 9.f; vy = -JUMP_V; fastfall = 0;
    wallJumps++; jumps = AIR_JUMPS; recovered = 0;  // touching the stage gives your options back
    emit(Ev::WallJump);
  } else if (jumps > 0) {
    buf[B_JUMP] = 0;
    vy = -JUMP_V * 0.92f; jumps--; fastfall = 0;
    if (std::fabs(inp.mx) > 0.3f) vx = inp.mx * def->airSpeed();
    emit(Ev::Jump);
  }
}

void Fighter::updNormal(const Stage& s) {
  if (!guard && std::fabs(inp.mx) > 0.3f) facing = inp.mx > 0 ? 1 : -1;
  if (onGround) {
    if (dashT > 0) {
      dashT--;
      vx = dashDir * def->speed() * 1.75f;
      if (inp.mx * dashDir < -0.3f) dashT = 0;
    } else {
      float target = inp.mx * def->speed() * (guard ? 0.45f : 1.f);
      vx = approach(vx, target, std::fabs(target) > std::fabs(vx) ? 1.5f : 1.8f);
    }
    if (!guard && inp.downP && plat >= 0 && s.plats[plat].soft) {
      dropT = 14; onGround = 0; y += 2; buf[B_JUMP] = 0;
    }
  } else {
    dashT = 0;
    float top = def->airSpeed();
    if (std::fabs(vx) > top) vx = approach(vx * 0.985f, inp.mx * top, 0.25f);
    else vx = approach(vx, inp.mx * top, 0.6f);
    if (inp.my > 0.7f && vy > -2) fastfall = 1;
  }
  if (!guard) tryJump();
  if (buf[B_BREAK] && Duel::startBreakOrSwap(*this)) { buf[B_BREAK] = 0; return; }
  if (buf[B_DODGE] && Actions::startDodge(*this)) { buf[B_DODGE] = 0; return; }
  if (buf[B_HEAVY] && Duel::tryParry(*this, *game->opponentOf(this))) { buf[B_HEAVY] = 0; return; }
  if (buf[B_HEAVY] && Actions::startAttack(*this, true, false)) return;
  if (buf[B_LIGHT]) Actions::startAttack(*this, false, false);
}

void Fighter::physics(const Stage& s) {
  const St st = state;
  const Plat& g = s.ground;
  bool wasGround = onGround;
  if (!onGround) {
    bool hover = (st == St::Dodge && dodge.air && t < 16) ||
                 (st == St::Attack && atk.gc && t < startup() + move().active);
    if (hover) { if (st == St::Attack) vy = 0; }
    else vy += st == St::Hitstun ? GRAV * 0.55f : GRAV;
    if (fastfall && st == St::Normal) vy = std::max(vy, FAST_FALL);
    float cap = st == St::Hitstun ? 24 : fastfall ? FAST_FALL : MAX_FALL;
    if (st == St::Attack && atk.slot == GPOUND) cap = FAST_FALL;
    if (wall && st == St::Normal && inp.mx * wall > 0.3f && wallJumps < MAX_WALL_JUMPS) { cap = WALL_SLIDE; fastfall = 0; }
    if (vy > cap) vy = cap;
  }
  float px = x, py = y;
  x += vx;
  bool beside = y > g.y + 1 && y - h() < g.y + g.h;
  if (beside && x + 18 > g.x && x - 18 < g.x + g.w) {  // the main platform is solid
    x = px < g.x + g.w / 2 ? g.x - 18 : g.x + g.w + 18;
    vx = st == St::Hitstun ? -vx * 0.5f : 0;
  }
  wall = 0;
  if (beside && !wasGround) {
    if (std::fabs(x + 18 - g.x) < 4) wall = 1;
    else if (std::fabs(x - 18 - g.x - g.w) < 4) wall = -1;
  }
  y += vy;
  onGround = 0; plat = -1;
  if (vy >= 0) {
    for (int i = 0; i < (int)s.plats.size(); i++) {
      const Plat& p = s.plats[i];
      if (p.soft && (dropT > 0 || (st == St::Attack && atk.slot == GPOUND))) continue;
      if (x > p.x - 10 && x < p.x + p.w + 10 && py <= p.y + 0.5f && y >= p.y) {
        y = p.y; plat = i; onGround = 1; break;
      }
    }
  } else if (y - h() < g.y + g.h && py - h() >= g.y + g.h - 1 && x + 18 > g.x && x - 18 < g.x + g.w) {
    y = g.y + g.h + h(); vy = 0;  // bonk the underside
  }
  if (onGround && !wasGround) land(st);
  if (onGround) vy = 0;
}

void Fighter::land(St st) {
  jumps = AIR_JUMPS; recovered = 0; fastfall = 0; wallJumps = 0;
  if (st == St::Hitstun && vy > 9) {
    vy = -vy * 0.45f; onGround = 0; y -= 1;
    emit(Ev::GroundBounce);
    return;
  }
  if (st == St::Attack && atk.slot == GPOUND) t = std::max(t, startup() + move().active);
  if (vy > 3) { EvData e; e.v = vy; emit(Ev::Land, e); }
}
