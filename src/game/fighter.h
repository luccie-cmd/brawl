// Fighter: state, movement physics and per-tick state dispatch.
#pragma once
#include <string>
#include <vector>
#include "../core/color.h"
#include "data.h"
#include "stage.h"
#include "types.h"

struct Attack {
  int id = 0;
  bool heavy = false;
  int dir = MID;
  const AtkData* data = nullptr;
  int windup = 0, active = 0, recovery = 0;
  bool hit = false, air = false;
  int phase = 0;  // 0 windup, 1 active, 2 recovery
};

struct DodgeInfo {
  bool air = false;
  int dir = 0, dur = 0, i0 = 0, i1 = 0;
  float dx = 0, dy = 0;
};

// Weapon pose: grip, angle (0 = forward, negative = up) and phi, a depth rotation
// used to foreshorten horizontal swings.
struct WPose { float gx = 0, gy = 0, ang = 0, phi = 0; };
struct Pose {
  float lean = 0, rot = 0, hipY = 0, alpha = 1, sx = 1, sy = 1;
  bool reach = false, tuck = false;
  float feet[2][2] = {};
  WPose w;
};
struct TrailPt { float tx, ty, bx, by; int age; bool heavy; };
struct CapePt { float x, y, px, py; };
constexpr int CAPE_N = 7;

struct Anim {
  int t = 0, flash = 0, dmgShake = 0, atkId = -1;
  float run = 0, spin = 0, guardT = 0;
  std::vector<TrailPt> trail;
  CapePt cape[CAPE_N];
  bool hasCape = false, hasW = false, hasAtkFrom = false, glint = false, hasPose = false;
  WPose w, atkFrom;
  Pose pose;
};

struct Stats { float dealt = 0; int parries = 0, blocks = 0, gbs = 0, kos = 0; };

enum { B_JUMP, B_LIGHT, B_HEAVY, B_DODGE, B_GB, NBUF };
class Game;

struct Fighter {
  const CharDef* def;
  int idx;
  float spawnX, spawnY;
  bool cpu = false;
  int device = -1;
  Col team;
  std::string tag;
  int stocks = 3;
  float damage = 0;
  Game* game = nullptr;
  Stats stats;
  Anim anim;
  Intent inp;

  float x = 0, y = 0, vx = 0, vy = 0;
  int facing = 1;
  bool onGround = false;
  int jumps = 0;
  bool airDash = true, fastfall = false;
  St state = St::Normal;
  int t = 0;
  bool hasAtk = false;
  Attack atk;
  int stun = 0;
  float stunKb = 0;
  int stance = MID;
  bool guard = false;
  float stamina = 100;
  bool exhausted = false;
  int stamDelay = 0, invuln = 0;
  int buf[NBUF] = {};
  int dropT = 0, chain = 0;
  Fighter* grabTarget = nullptr;
  int grabT = 0, grabDir = 0;
  Fighter* grabbedBy = nullptr;
  DodgeInfo dodge;
  const Plat* platform = nullptr;

  Fighter(const CharDef* d, int idx, float sx, float sy, Col team, const std::string& tag, int stocks = 3);
  void respawn(bool initial);
  float h() const { return def->height; }
  bool alive() const { return state != St::Dead; }
  Rect hurtbox() const { return {x - 22, y - h(), 44, h()}; }
  bool isInvuln() const;
  void setState(St s) { state = s; t = 0; }
  void emit(Ev e, const EvData& d = EvData());
  void spend(float n);
  void regen();
  bool canStance() const;
  void feed(const Intent& in);
  void update(Game& g);

 private:
  void updNormal(Fighter* opp);
  void physics(const Stage& s);
  void land(St st);
};
