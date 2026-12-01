// Super Hard: frame-perfect decision making. Uses exact frame data instead of
// dice rolls, so every rule below is a guarantee rather than a tendency.
#include <algorithm>
#include <cmath>
#include "ai.h"
#include "combat.h"
#include "game.h"

namespace {
constexpr int PARRY_WIN_HEAVY = 13, PARRY_WIN_LIGHT = 9;  // must match Combat::tryParry
constexpr int GB_CHECK_FRAME = 7;                          // must match Actions::updGB
bool canAct(const Fighter& f) { return f.state == St::Normal || f.state == St::Blockstun; }
}  // namespace

// A light is only thrown if (a) the target will still be in reach when it comes
// out, accounting for their current slide, and (b) the hitstun it causes outlasts
// our own remaining recovery, so the opponent can never act first.
bool AI::lightIsSafe(const Fighter& f, const Fighter& o, int windup) {
  const AtkData& L = f.def->light;
  float slide = 0, v = o.vx;
  for (int i = 0; i < windup; i++) { slide += v; v *= o.onGround ? 0.86f : 0.975f; }
  float futureDx = std::fabs(o.x + slide - f.x);
  if (futureDx > f.def->reach - 12) return false;
  float dmg = o.damage + L.dmg;
  float kb = Combat::knockback(L.base, L.growth, dmg, o.def->weight);
  int stun = std::min(75, (int)std::lround(10 + kb * 1.9f));
  int myRemaining = (L.active - 1) + L.recovery;
  return stun > myRemaining + 3;
}

// Defense: block in the right direction from the attack's first frame, and parry
// the instant the parry window opens (before any feint is still possible).
bool AI::perfectDefend(Fighter& f, Fighter& o, Intent& in) {
  float adx = std::fabs(o.x - f.x), ady = std::fabs(o.y - f.y);
  // Guard break incoming: start an attack so the grab bounces off, then it lands.
  if (o.state == St::GB && o.t < GB_CHECK_FRAME - 1 && f.state == St::Normal && adx < 84 && ady < 60) {
    in.light = true;
    in.stance = stance;
    in.mx = (o.x > f.x ? 1.f : -1.f) * 0.4f;
    return true;
  }
  if (o.state != St::Attack || !o.hasAtk || o.t >= o.atk.windup + o.atk.active) return false;
  if (!canAct(f) || adx > o.def->reach + 110 || ady > 170) return false;
  const Attack& a = o.atk;
  in.guard = true;
  in.stance = a.dir;
  int left = a.windup - o.t, win = a.heavy ? PARRY_WIN_HEAVY : PARRY_WIN_LIGHT;
  bool parryable = left >= 1 && left <= win && adx <= o.def->reach + 80 && ady <= 160;
  if (parryable) in.heavy = true;  // stance input is applied before the parry check this tick
  return true;
}

// While our own attack is winding up: cancel it whenever it would be blocked,
// parried, or beaten to the punch; keep combos going when they're guaranteed.
void AI::perfectAttackControl(Fighter& f, Fighter& o, Intent& in) {
  const Attack& a = f.atk;
  int myLeft = a.windup - f.t;
  bool canFeint = a.heavy && f.t < a.windup - 4;
  if (canFeint) {
    float adx = std::fabs(o.x - f.x), ady = std::fabs(o.y - f.y);
    bool matched = o.stance == a.dir;                       // could block or parry it
    bool avoiding = o.state == St::Dodge || !o.onGround;    // i-frames / jumping away
    bool outOfRange = adx > f.def->reach - 8 || ady > 60;   // would whiff
    bool beaten = (o.state == St::Attack && o.hasAtk && o.t < o.atk.windup && (o.atk.windup - o.t) <= myLeft + 2) ||
                  o.state == St::GB;
    // Cancel (dodge-feint, never into a guard break) unless the hit is certain to land.
    if (matched || avoiding || outOfRange || beaten) { in.dodge = true; return; }
  }
  // Guaranteed follow-ups after a hit.
  if (a.hit && a.phase == 2 && f.chain < 2 && o.state == St::Hitstun) {
    int nextWindup = std::max(8, f.def->light.windup - 3);
    if (o.stun - o.t > nextWindup + 3 && lightIsSafe(f, o, nextWindup)) {
      in.light = true;
      in.stance = irand(3);
    }
  }
}

// Neutral: guard (free, since every attack gets parried), keep pressure with
// heavies aimed where the opponent isn't guarding, and manage stamina.
void AI::perfectNeutral(Fighter& f, Fighter& o, Intent& in) {
  if (f.state != St::Normal) return;
  const CharDef& d = *f.def;
  const Plat& g = f.game->stage.ground;
  float dx = o.x - f.x, adx = std::fabs(dx), dy = o.y - f.y;
  float dirTo = dx != 0 ? signf(dx) : 1.f;

  bool oOff = o.x < g.x || o.x > g.x + g.w;
  float tx = oOff ? clampf(o.x, g.x + 50, g.x + g.w - 50) : o.x;  // edge-guard, never chase off-stage
  float want = tx - f.x;
  if (std::fabs(want) > d.reach * 0.7f) in.mx = signf(want);
  if (dy < -110 && adx < 260 && f.onGround && jumpCd <= 0 && !oOff) { in.jump = true; jumpCd = 40; }
  if (dy > 90 && f.onGround && f.platform && f.platform->soft && jumpCd <= 0) { in.downP = true; jumpCd = 30; }
  if (!f.onGround && dy < -60 && f.vy > 0 && f.jumps > 0 && jumpCd <= 0 && !oOff) { in.jump = true; jumpCd = 25; }
  if (f.onGround && !in.jump) { in.guard = true; in.stance = stance; }

  bool inRange = adx < d.reach && std::fabs(dy) < 80;
  bool oCanStrike = o.state == St::Normal || o.state == St::Blockstun;
  if (inRange && cool <= 0 && f.stamina > 45 && oCanStrike && o.onGround && f.onGround) {
    int dir = o.guard ? (o.stance + 1 + irand(2)) % 3 : irand(3);  // aim where they're not guarding
    in.heavy = true;
    in.stance = stance = dir;
    in.mx = dirTo * 0.4f;
    cool = 18 + irand(20);
  }
}
