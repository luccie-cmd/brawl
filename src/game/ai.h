// CPU opponent with four difficulty levels. It reads the same move data as the
// game: candidate attacks are checked against where the target will be when the
// hitbox comes out. Levels differ in reaction time, accuracy and follow-ups.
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
    int react;       // frames before an attack is noticed
    float parry, block, dodge;  // chance to answer an attack each way (tried in this order)
    float tech;      // chance to counter a guard break
    float gb;        // chance to break a guard instead of attacking into it
    float combo;     // chance to follow up on a hit
    float punish;    // chance to hit someone stuck in recovery
    float aggro;     // attack frequency
    float recover;   // chance to recover properly when knocked off-stage
    float idle;      // chance to stand around for a while
    bool exact;      // only commits to attacks that will connect
  };
  Params p;
  float cool = 40;
  int jumpCd = 0, idleT = 0, recoverRoll = -1, seenId = -1, spacing = 0, spaceT = 0;
  enum Answer { NONE, PARRY, BLOCK, DODGE } answer = NONE;
  int chainId = -1, techRoll = -1, guardT = 0, stance = MID;
  bool chainOk = false, guarding = false, stuck = false, stuckRoll = false;

  bool recover(Fighter& f, const Plat& g, Intent& in);
  bool defend(Fighter& f, Fighter& o, Intent& in);
  bool attack(Fighter& f, Fighter& o, int window, Intent& in);
  void neutral(Fighter& f, Fighter& o, const Plat& g, Intent& in);
};
