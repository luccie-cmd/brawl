#include "ai.h"
#include <algorithm>
#include <cmath>
#include "actions.h"
#include "combat.h"
#include "duel.h"
#include "game.h"

namespace {
int clampLevel(int l) { return l < 0 ? 0 : l >= AI_LEVELS ? AI_LEVELS - 1 : l; }

// Frames the target cannot act for (0 = free to act).
int stuckFor(const Fighter& o) {
  if (o.state == St::Hitstun) return o.stun - o.t;
  if (o.state == St::Dodge && o.t > o.dodge.i1) return o.dodge.dur - o.t;
  if (o.state == St::Attack && o.hasAtk) {
    const Move& m = o.move();
    if (o.t >= o.startup() + m.active) return o.startup() + m.active + o.recoveryOf(m) - o.t;
  }
  if (o.state == St::Stagger) return o.stun - o.t;
  if (o.state == St::Break && o.t > Duel::GB_HIT) return Duel::GB_END - o.t;
  return 0;
}

Vec2 predict(const Fighter& o, int frames) {
  float x = o.x, y = o.y, vx = o.vx, vy = o.vy;
  for (int i = 0; i < frames; i++) {
    if (!o.onGround) vy = std::min(vy + (o.state == St::Hitstun ? 0.47f : 0.85f), 16.f);
    x += vx; y += vy;
    if (o.state == St::Hitstun) vx *= o.onGround ? 0.86f : 0.975f;
  }
  const Plat& g = o.game->stage.ground;
  if (o.y <= g.y && y > g.y && x > g.x && x < g.x + g.w) y = g.y;
  return {x, y};
}

void press(Intent& in, int slot, float dir) {
  in.mx = dir * 0.2f;  // turn around without choosing a side attack
  in.my = 0;
  if (slot == SLIGHT || slot == SAIR || slot == SSIG) in.mx = dir;
  if (slot == DLIGHT || slot == DAIR || slot == DSIG || slot == GPOUND) in.my = 1;
  (slot >= RECOVERY ? in.heavy : in.light) = true;
}
void guard(Intent& in, int zone) {
  in.guard = true;
  in.mx = 0;
  in.my = zone == HIGH ? -1.f : zone == LOW ? 1.f : 0.f;
}
}  // namespace

const char* aiLevelName(int level) {
  static const char* N[AI_LEVELS] = {"SUPER EASY", "EASY", "MEDIUM", "HARD", "SUPER HARD"};
  return N[clampLevel(level)];
}

AI::AI(int level) {
  //                           react parry block dodge tech gb | combo punish aggro recov idle exact
  static const Params L[AI_LEVELS] = {{45, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.15f, 0.4f, 1.f, false},
                                      {30, 0.f, 0.15f, 0.05f, 0.05f, 0.1f, 0.05f, 0.15f, 0.35f, 0.6f, 0.5f, false},
                                      {14, 0.08f, 0.45f, 0.2f, 0.3f, 0.4f, 0.4f, 0.5f, 0.75f, 0.95f, 0.08f, false},
                                      {9, 0.25f, 0.6f, 0.4f, 0.6f, 0.65f, 0.8f, 0.9f, 0.95f, 1.f, 0.f, true},
                                      {3, 0.6f, 0.9f, 0.9f, 0.95f, 0.85f, 1.f, 1.f, 1.2f, 1.f, 0.f, true}};
  p = L[clampLevel(level)];
}

Intent AI::think(Fighter& f, Fighter* o) {
  Intent in;
  if (!o || !f.alive()) return in;
  const Plat& g = f.game->stage.ground;
  cool--; jumpCd--;
  if (idleT > 0) idleT--;
  if (recover(f, g, in) || !o->alive()) return in;
  if (f.state == St::Grabbed) {
    if (techRoll < 0) techRoll = frand() < p.tech;
    in.gb = techRoll && f.t >= std::min(12, p.react);
    return in;
  }
  techRoll = -1;
  if (f.state == St::Grabbing) { in.mx = f.x >= g.x + g.w / 2 ? 1.f : -1.f; return in; }  // toward the nearest edge
  // Feint vow strikes that are about to run into the right guard.
  if (p.exact && f.state == St::Attack && f.atk.slot >= NSIGN && o->guard && o->stance == Duel::zoneOf(f.move()) &&
      f.t == f.startup() - 8 && frand() < p.gb) {
    (frand() < 0.6f ? in.gb : in.dodge) = true;
    return in;
  }
  if (Actions::canCombo(f) && o->state == St::Hitstun) {
    if (chainId != f.atk.id) { chainId = f.atk.id; chainOk = frand() < p.combo; }
    if (chainOk) attack(f, *o, stuckFor(*o), in);
    return in;
  }
  if (defend(f, *o, in) || f.state != St::Normal) return in;

  // Combo a stunned target or punish a whiff: decided once per opening.
  int window = stuckFor(*o);
  if (window > 0 && !stuck) stuckRoll = frand() < (o->state == St::Hitstun ? p.combo : p.punish);
  stuck = window > 0;
  if (stuck && stuckRoll && attack(f, *o, window, in)) return in;
  neutral(f, *o, g, in);
  return in;
}

bool AI::recover(Fighter& f, const Plat& g, Intent& in) {
  bool off = f.x < g.x - 5 || f.x > g.x + g.w + 5, low = f.y > g.y + 5;
  if (f.onGround || !(off || low)) { recoverRoll = -1; return false; }
  if (recoverRoll < 0) recoverRoll = frand() < p.recover ? 1 : 0;
  float toC = f.x < g.x + g.w / 2 ? 1.f : -1.f;
  if (!recoverRoll) { in.mx = toC * 0.3f; return true; }  // panics and drifts
  in.mx = !off && low ? -toC : toC;                       // under the stage: get out first
  if (f.state != St::Normal || jumpCd > 0) return true;
  if (f.wall && f.y > g.y + 20 && f.wallJumps < Fighter::MAX_WALL_JUMPS) { in.jump = true; jumpCd = 12; }
  else if (f.vy > 0 && f.y > g.y - 120) {
    if (f.jumps > 0) { in.jump = true; jumpCd = 14; }
    else if (!f.recovered) { in.heavy = true; jumpCd = 20; }
    else if (f.dodgeCd == 0) { in.dodge = true; in.my = -0.8f; }
  }
  return true;
}

// Answer an attack that would connect: parry it, block its direction, or dodge.
bool AI::defend(Fighter& f, Fighter& o, Intent& in) {
  if (o.state != St::Attack || !o.hasAtk) return false;
  const Move& m = o.move();
  int left = o.startup() - o.t;
  bool feint = f.state == St::Attack && f.atk.slot >= NSIGN && f.t < f.startup() - 6 && left < f.startup() - f.t;
  if (f.state != St::Normal && f.state != St::Blockstun && !feint) return false;
  if (seenId != o.atk.id) {
    seenId = o.atk.id;
    answer = frand() < p.parry ? PARRY : frand() < p.block ? BLOCK : frand() < p.dodge ? DODGE : NONE;
  }
  if (answer == NONE || o.t < p.react || left < -m.active) return false;
  Vec2 at = predict(o, std::max(0, left));
  Rect hb = Combat::hitbox(o, m, at.x, at.y, o.facing);
  if (!overlap({hb.x - 35, hb.y - 15, hb.w + 70, hb.h + 30}, f.hurtbox())) return false;
  if (feint) { in.dodge = f.onGround && left > 2; return in.dodge; }  // too slow: cancel and defend
  if (answer == DODGE || !f.onGround) {
    if (left > 4 || left < -1 || f.dodgeCd > 0) return false;
    in.dodge = true;  // spot dodge keeps us close enough to punish
    answer = NONE;
    return true;
  }
  guard(in, Duel::zoneOf(m));
  if (answer == PARRY && f.guard && left >= 1 && left <= Duel::parryWindow(o) - 2) in.heavy = true;
  return true;
}

// Press the best attack that will connect within `window` frames (0 = no limit).
bool AI::attack(Fighter& f, Fighter& o, int window, Intent& in) {
  float dir = o.x >= f.x ? 1.f : -1.f;
  int slots[6], n = 0;
  if (f.onGround) for (int s : {NLIGHT, SLIGHT, DLIGHT, NSIGN, SSIG, DSIG}) slots[n++] = s;
  else for (int s : {NAIR, SAIR, DAIR, RECOVERY, GPOUND}) if (s != RECOVERY || !f.recovered) slots[n++] = s;
  int best = -1;
  float bestScore = 0;
  for (int i = 0; i < n; i++) {
    const Move& m = moveFor(*f.def, f.weapon, slots[i]);
    int su = f.startupOf(slots[i], f.state == St::Attack);
    if (window > 0 && su + 1 >= window) continue;
    if (p.exact && o.guard && o.stance == Duel::zoneOf(m)) continue;  // would be blocked
    if (o.comboHits > 0 && (f.comboUsed >> slots[i] & 1)) continue;  // stale in this combo
    Vec2 to = predict(o, su + 1), me = predict(f, su + 1);
    if (f.onGround) me = {f.x + f.vx * 3, f.y};
    float reach = m.vx * (m.active - 1) * 0.7f;
    Rect hb = Combat::hitbox(f, m, me.x + dir * reach, me.y, (int)dir);
    float slack = p.exact ? -6.f : 14.f;
    Rect hurt = {to.x - 22 - slack, to.y - o.h() - slack, 44 + 2 * slack, o.h() + 2 * slack};
    if (!overlap(hb, hurt)) continue;
    float kb = Combat::knockback(m.base, m.growth, o.damage, o.def->weight());
    float score = m.dmg + (kb > 26 ? kb : 0) + m.stun * 0.25f + frand() * (p.exact ? 4 : 12);
    if (window == 0) score -= su * 0.9f + m.recovery * 0.3f + (slots[i] >= NSIGN ? 8 : 0);  // unsafe in neutral
    if (slots[i] == GPOUND && o.x < f.game->stage.ground.x) continue;
    if (best < 0 || score > bestScore) { best = slots[i]; bestScore = score; }
  }
  if (best < 0) return false;
  press(in, best, dir);
  cool = (30 + frand() * 60) / p.aggro;
  return true;
}

void AI::neutral(Fighter& f, Fighter& o, const Plat& g, Intent& in) {
  if (idleT > 0) return;  // daydreaming
  if (cool <= 0 && frand() < p.idle * 0.02f) { idleT = 30 + irand(70); return; }
  bool oOff = o.x < g.x || o.x > g.x + g.w;
  float tx = oOff ? clampf(o.x, g.x + 60, g.x + g.w - 60) : o.x;  // edge-guard from the ledge
  float dx = tx - f.x, adx = std::fabs(dx), dy = o.y - f.y;
  if (--spaceT <= 0) { spacing = 50 + irand(90); spaceT = 20 + irand(40); }

  bool close = std::fabs(o.x - f.x) < 95 && std::fabs(dy) < 50 && f.onGround;
  if (close && cool <= 0 && o.guard && frand() < p.gb) {
    f.facing == (o.x >= f.x ? 1 : -1) ? in.gb = true : in.mx = signf(o.x - f.x);
    if (in.gb) cool = 30;
    return;
  }
  bool late = p.punish > 0.4f && o.state == St::Attack && o.t < o.startup();  // swinging now would lose the race
  if (cool <= 0 && !late && !o.isInvuln() && attack(f, o, 0, in)) return;
  if (o.invuln > 20) { in.mx = adx < 260 ? -signf(dx) : 0.f; return; }  // wait out respawn protection
  if (f.onGround && !f.guard && adx > 380 && frand() < 0.012f) { in.my = 1; in.gb = true; return; }  // swap weapons
  if (adx > spacing) in.mx = signf(dx);
  else if (cool > 12 && adx < spacing - 30) in.mx = -signf(dx);
  if (f.onGround && adx > 320 && p.aggro > 0.7f && f.dashT == 0 && frand() < 0.08f) in.dodge = true;
  if (dy < -110 && adx < 260 && jumpCd <= 0 && !oOff && (f.onGround || (f.vy > 0 && f.jumps > 0))) { in.jump = true; jumpCd = 24; }
  if (dy > 90 && f.plat > 0 && jumpCd <= 0) { in.downP = true; jumpCd = 30; }
  if (--guardT <= 0) { guardT = 25 + irand(40); stance = irand(3); guarding = frand() < 0.15f + p.block * 0.75f; }
  if (guarding && f.onGround && std::fabs(o.x - f.x) < 200 && o.onGround && !in.jump && !in.dodge && !in.downP) {
    float mx = in.mx;
    guard(in, stance);
    in.mx = mx;
  }
}
