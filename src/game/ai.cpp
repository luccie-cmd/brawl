#include "ai.h"
#include <cmath>
#include "game.h"

const char* aiLevelName(int level) {
  static const char* N[AI_LEVELS] = {"EASY", "MEDIUM", "HARD", "SUPER HARD"};
  return N[level < 0 ? 0 : level >= AI_LEVELS ? AI_LEVELS - 1 : level];
}

AI::AI(int level) {
  //                react block parry dodge tech  guard punish aggro gb    feint chain recov idle  perfect
  static const Params L[AI_LEVELS] = {
      {45, 0.1f, 0.f, 0.02f, 0.f, 0.12f, 0.15f, 0.3f, 0.03f, 0.f, 0.f, 0.55f, 0.5f, false},
      {20, 0.55f, 0.12f, 0.12f, 0.3f, 0.6f, 0.6f, 0.7f, 0.35f, 0.08f, 0.25f, 0.95f, 0.08f, false},
      {10, 0.88f, 0.55f, 0.25f, 0.7f, 0.92f, 1.f, 1.f, 0.6f, 0.3f, 0.4f, 1.f, 0.f, false},
      {0, 1.f, 1.f, 0.f, 1.f, 1.f, 1.f, 1.f, 0.f, 1.f, 1.f, 1.f, 0.f, true},
  };
  p = L[level < 0 ? 0 : level >= AI_LEVELS ? AI_LEVELS - 1 : level];
}

Intent AI::think(Fighter& f, Fighter* o) {
  Intent in;
  if (!o || !o->alive() || !f.alive()) return in;
  const Plat& g = f.game->stage.ground;
  cool--; jumpCd--; stanceCd--; guardT--;
  if (idleT > 0) idleT--;

  if (recover(f, g, in)) return in;
  if (f.state == St::Grabbed) {
    if (techRoll < 0) techRoll = frand() < p.tech ? 1 : 0;
    if (techRoll && f.t >= std::fmin(12.f, p.react * 0.6f)) in.gb = true;
    return in;
  }
  techRoll = -1;
  if (f.state == St::Grabbing) { in.mx = f.x >= g.x + g.w / 2 ? 1.f : -1.f; return in; }
  if (p.perfect ? perfectDefend(f, *o, in) : defend(f, *o, in)) return in;
  if (f.state == St::Attack) { duringAttack(f, *o, in); return in; }
  if (f.state == St::Normal && punish(f, *o, in)) return in;
  if (p.perfect) perfectNeutral(f, *o, in);
  else neutral(f, *o, g, in);
  return in;
}

bool AI::recover(Fighter& f, const Plat& g, Intent& in) {
  bool off = f.x < g.x - 5 || f.x > g.x + g.w + 5;
  bool low = f.y > g.y + 5;
  if (f.onGround || !(off || low)) { recoverRoll = -1; return false; }
  if (recoverRoll < 0) recoverRoll = frand() < p.recover ? 1 : 0;
  float toC = f.x < g.x + g.w / 2 ? 1.f : -1.f;
  if (!recoverRoll) { in.mx = toC * 0.3f; return true; }  // panics and drifts
  in.mx = !off && low ? -toC : toC;  // under the stage: drift outward first
  if (f.state == St::Hitstun) return true;
  if (f.vy > 0 && jumpCd <= 0 && f.jumps > 0) { in.jump = true; jumpCd = 14; }
  else if (f.jumps == 0 && f.airDash && f.vy > 2 && f.state == St::Normal && off) {
    in.dodge = true; in.mx = toC * 0.6f; in.my = -0.8f;
  }
  return true;
}

bool AI::defend(Fighter& f, Fighter& o, Intent& in) {
  if (o.state != St::Attack || !o.hasAtk || o.t >= o.atk.windup + o.atk.active) return false;
  if (f.state != St::Normal && f.state != St::Blockstun) return false;
  const Attack& a = o.atk;
  if (mem.id != a.id) {
    mem = Mem();
    mem.id = a.id;
    mem.block = frand() < p.block;
    mem.parry = frand() < (a.heavy ? p.parry : p.parry * 0.3f);
    mem.dodge = frand() < p.dodge;
    mem.wrong = (a.dir + 1 + irand(2)) % 3;
  }
  mem.seen++;
  if (std::fabs(o.x - f.x) > o.def->reach + 90 || std::fabs(o.y - f.y) > 140) return false;
  if (mem.seen < p.react) { in.guard = guarding; in.stance = stance; return true; }  // hasn't noticed yet
  if (mem.parry) {
    in.stance = a.dir; in.guard = true;
    if (!mem.done && a.windup - o.t <= 8) { in.heavy = true; mem.done = true; }
    return true;
  }
  if (mem.block) { in.guard = true; in.stance = a.dir; return true; }
  if (mem.dodge && f.onGround && !mem.done) {
    in.dodge = true;
    float s = signf(o.x - f.x);
    in.mx = s != 0 ? -s : 1.f;
    mem.done = true;
    return true;
  }
  in.guard = guarding; in.stance = mem.wrong;  // read it wrong
  return true;
}

void AI::duringAttack(Fighter& f, Fighter& o, Intent& in) {
  if (!f.hasAtk) return;
  if (p.perfect) { perfectAttackControl(f, o, in); return; }
  const Attack& a = f.atk;
  if (plan.on && a.heavy && f.t == plan.at) {
    if (plan.gb) in.gb = true; else in.dodge = true;
    plan.on = false;
  }
  if (chainId != a.id) { chainId = a.id; chainOk = frand() < p.chain; }
  if (chainOk && a.hit && a.phase == 2 && f.chain < 2) {
    in.stance = irand(3);
    if (frand() < 0.75f) in.light = true; else in.heavy = true;
    chainOk = false;
  }
}

// Attack an opponent who is stuck in a stagger / recovery / whiffed action.
bool AI::punish(Fighter& f, Fighter& o, Intent& in) {
  const CharDef& d = *f.def;
  float dx = o.x - f.x, adx = std::fabs(dx), dirTo = dx != 0 ? signf(dx) : 1.f;
  int left = 0;  // frames the opponent is still stuck for
  if (o.state == St::Stagger) left = o.stun - o.t;
  else if (o.state == St::GB && o.t > 9) left = 30 - o.t;
  else if (o.state == St::Attack && o.hasAtk && o.atk.phase == 2) left = o.atk.windup + o.atk.active + o.atk.recovery - o.t;
  else if (o.state == St::Dodge && o.t > o.dodge.i1) left = o.dodge.dur - o.t;
  if (left <= 0 || adx > d.reach + 20 || std::fabs(o.y - f.y) > 80) return false;
  long key = (long)o.state * 1000003L + (f.game->frame - o.t);
  if (key != punishKey) { punishKey = key; punishOk = frand() < p.punish; }
  if (!punishOk || (!p.perfect && cool >= 25)) return false;
  bool heavyFits = left > d.heavy.windup + 1;
  if (p.perfect) {  // only guaranteed punishes, with a safety margin
    heavyFits = left > d.heavy.windup + 4 && std::fabs(o.x + o.vx * d.heavy.windup * 0.6f - f.x) < d.reach - 12;
    if (!heavyFits && (left <= d.light.windup + 3 || !lightIsSafe(f, o, d.light.windup))) return false;
  }
  in.mx = dirTo * 0.4f;
  in.stance = stance = irand(3);
  if (heavyFits) in.heavy = true; else in.light = true;
  punishOk = false;
  cool = 25;
  return true;
}

void AI::neutral(Fighter& f, Fighter& o, const Plat& g, Intent& in) {
  if (f.state != St::Normal) return;
  const CharDef& d = *f.def;
  float dx = o.x - f.x, adx = std::fabs(dx), dy = o.y - f.y;
  float dirTo = dx != 0 ? signf(dx) : 1.f;
  if (stanceCd <= 0) { stance = irand(3); stanceCd = 40 + (int)(frand() * 80); }
  if (guardT <= 0) { guarding = frand() < p.guard; guardT = 30 + irand(40); }
  if (idleT > 0) return;  // daydreaming
  if (cool <= 0 && frand() < p.idle * 0.02f) { idleT = 30 + irand(70); return; }

  bool oOff = o.x < g.x || o.x > g.x + g.w;
  float tx = oOff ? clampf(o.x, g.x + 60, g.x + g.w - 60) : o.x;
  float want = tx - f.x;
  if (f.exhausted && adx < 300 && p.guard > 0.5f) { in.mx = -dirTo; return; }
  if (std::fabs(want) > d.reach * 0.75f) in.mx = signf(want);

  if (dy < -110 && adx < 260 && f.onGround && jumpCd <= 0) { in.jump = true; jumpCd = 40; }
  if (dy > 90 && f.onGround && f.platform && f.platform->soft && jumpCd <= 0) { in.downP = true; jumpCd = 30; }
  if (!f.onGround && dy < -60 && f.vy > 0 && f.jumps > 0 && jumpCd <= 0 && !oOff) { in.jump = true; jumpCd = 25; }
  if (adx < 280 && f.onGround && !in.jump && guarding) { in.guard = true; in.stance = stance; }

  bool inRange = adx < d.reach + 5 && std::fabs(dy) < 90;
  if (inRange && cool <= 0) {
    float r = frand();
    in.mx = dirTo * 0.4f;
    if (o.guard && r < p.gb * 0.6f) in.gb = true;
    else if (r < 0.62f) { in.light = true; in.stance = stance = irand(3); }
    else {
      in.heavy = true; in.stance = stance = irand(3);
      plan.on = frand() < p.feint;
      plan.at = 8 + irand(8);
      plan.gb = frand() < 0.6f;
    }
    cool = (30 + frand() * 50) / p.aggro;
  }
}
