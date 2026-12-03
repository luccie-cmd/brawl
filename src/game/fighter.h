// Fighter: state, movement physics and per-tick state dispatch.
#pragma once
#include <string>
#include <vector>
#include "../core/color.h"
#include "data.h"
#include "stage.h"

struct Attack {
  int32_t id = 0, slot = 0, charge = 0;
  enum { HIT = 1, BLOCKED = 2 };
  int32_t hit = 0, gc = 0;   // gc = gravity cancelled ground move
  int32_t chain = 0;         // combo follow-up: comes out faster than an opener
};

struct DodgeInfo {
  int32_t air = 0, dur = 0, i0 = 0, i1 = 0;
  float dx = 0, dy = 0;
};

enum { B_JUMP, B_LIGHT, B_HEAVY, B_DODGE, B_BREAK, NBUF };

// Everything the simulation depends on, in 4-byte fields only (no padding, no
// pointers): rollback snapshots and the host -> client resync copy it verbatim.
struct FighterState {
  float x = 0, y = 0, vx = 0, vy = 0;
  float damage = 0, stunKb = 0;
  St state = St::Normal;
  Weapon weapon = Weapon::Sword;
  int32_t guard = 0, stance = MID;
  int32_t t = 0, facing = 1, onGround = 0, plat = -1;
  int32_t jumps = 0, recovered = 0, fastfall = 0, dropT = 0;
  int32_t wall = 0, wallJumps = 0;      // wall: -1 / 1 = touching one on that side
  int32_t dodgeCd = 0, dashT = 0, dashDir = 0;
  int32_t hasAtk = 0, atkSeq = 0, stun = 0, invuln = 0, stocks = 3;
  Attack atk;
  DodgeInfo dodge;
  int32_t buf[NBUF] = {};
  float dealt = 0;
  int32_t comboHits = 0;                  // hits taken without being able to act in between
  float comboDmg = 0;
  int32_t comboUsed = 0;                  // own moves (bit per Slot) already landed in this combo
  int32_t hits = 0, kos = 0, blocks = 0, parries = 0, bestCombo = 0;  // match statistics
};

// Weapon pose: grip, angle (0 = forward, negative = up) and phi, a depth rotation
// used to foreshorten horizontal swings.
struct WPose { float gx = 0, gy = 0, ang = 0, phi = 0; };
struct Pose {
  float lean = 0, rot = 0, hipY = 0, alpha = 1, sx = 1, sy = 1;
  bool tuck = false;
  float feet[2][2] = {};
  WPose w;
};
struct TrailPt { float tx, ty, bx, by; int age; bool heavy; };
struct CapePt { float x, y, px, py; };
constexpr int CAPE_N = 7;

struct Anim {
  int t = 0, flash = 0, dmgShake = 0, atkId = -1;
  int comboN = 0, comboT = 0;  // last combo taken, kept on screen for a moment
  float comboD = 0;
  float run = 0, spin = 0;
  std::vector<TrailPt> trail;
  CapePt cape[CAPE_N];
  bool hasCape = false, hasW = false, hasAtkFrom = false, glint = false, hasPose = false;
  WPose w, atkFrom;
  Pose pose;
};

class Game;

struct Fighter : FighterState {
  static constexpr int AIR_JUMPS = 2, MAX_WALL_JUMPS = 4, DODGE_CD = 150, MAX_CHARGE = 45;
  static constexpr int OPENER = 8;  // extra windup that makes grounded openers readable

  const CharDef* def;
  int idx;
  float spawnX, spawnY;
  bool cpu = false;
  int device = -1;
  Col team;
  std::string tag;
  Game* game = nullptr;
  Anim anim;
  Intent inp;

  Fighter(const CharDef* d, int idx, float sx, float sy, Col team, const std::string& tag, int stocks = 3);
  void respawn(bool initial);
  float h() const { return def->height; }
  bool alive() const { return state != St::Dead; }
  Rect hurtbox() const { return {x - 22, y - h(), 44, h()}; }
  bool isInvuln() const;
  const Move& move() const { return moveFor(*def, weapon, atk.slot); }
  int startupOf(int slot, bool chained) const;
  int startup() const { return startupOf(atk.slot, atk.chain); }
  int recoveryOf(const Move& m) const;  // dexterity shortens recovery
  bool heavyAtk() const { return atk.slot >= RECOVERY; }
  void setState(St s) { state = s; t = 0; }
  void emit(Ev e, const EvData& d = EvData());
  void feed(const Intent& in);
  void update(Game& g);

 private:
  void updNormal(const Stage& s);
  void tryJump();
  void physics(const Stage& s);
  void land(St st);
};
