// CPU opponent with four difficulty levels.
//   EASY       slow, hesitant, rarely guards, never parries, sometimes fails to recover
//   MEDIUM     reacts like a casual player
//   HARD       fast reads, frequent parries and punishes
//   SUPER HARD frame-perfect: reads every attack on its first frame, parries at the
//              earliest frame (beats feints), always counters guard breaks, and only
//              commits to attacks that are guaranteed or can still be feinted.
#pragma once
#include "fighter.h"

enum AILevel { AI_EASY = 0, AI_MEDIUM = 1, AI_HARD = 2, AI_SUPER = 3, AI_LEVELS = 4 };
const char* aiLevelName(int level);

class AI {
 public:
  explicit AI(int level);
  Intent think(Fighter& f, Fighter* o);

 private:
  struct Params {
    int react;          // frames before reacting to an attack indicator
    float block, parry, dodge, tech;  // chance to defend each way (rolled per attack / grab)
    float guard;        // fraction of neutral time spent holding guard
    float punish;       // chance to punish an opening (rolled per opening)
    float aggro;        // attack frequency multiplier
    float gb, feint, chain;
    float recover;      // chance to bother recovering after being knocked off-stage
    float idle;         // chance to stand around doing nothing for a while
    bool perfect;
  };
  struct Mem { int id = -1, seen = 0, wrong = MID; bool done = false, block = false, parry = false, dodge = false; };
  struct Plan { bool on = false; int at = 0; bool gb = false; };

  Params p;
  Mem mem;
  Plan plan;
  float cool = 40;
  int jumpCd = 0, stanceCd = 0, stance = MID, techRoll = -1;
  int guardT = 0, idleT = 0, recoverRoll = -1, chainId = -1;
  bool guarding = false, chainOk = false, punishOk = false;
  long punishKey = -1;

  bool recover(Fighter& f, const Plat& g, Intent& in);
  bool defend(Fighter& f, Fighter& o, Intent& in);
  void duringAttack(Fighter& f, Fighter& o, Intent& in);
  void neutral(Fighter& f, Fighter& o, const Plat& g, Intent& in);
  bool punish(Fighter& f, Fighter& o, Intent& in);
  // Super Hard only (ai_perfect.cpp)
  bool perfectDefend(Fighter& f, Fighter& o, Intent& in);
  void perfectAttackControl(Fighter& f, Fighter& o, Intent& in);
  void perfectNeutral(Fighter& f, Fighter& o, Intent& in);
  static bool lightIsSafe(const Fighter& f, const Fighter& o, int windup);  // hit lands and leaves us ahead
};
