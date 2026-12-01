// CPU opponent: reads attack indicators with a human-like reaction delay.
#pragma once
#include "fighter.h"

class AI {
 public:
  explicit AI(int level);
  Intent think(Fighter& f, Fighter* o);

 private:
  struct Params { int react; float block, parry, aggro, gb, feint, dodge, tech; };
  struct Mem { int id = -1, seen = 0, wrong = MID; bool done = false, block = false, parry = false, dodge = false; };
  struct Plan { bool on = false; int at = 0; bool gb = false; };

  Params p;
  Mem mem;
  Plan plan;
  float cool = 40;
  int jumpCd = 0, stanceCd = 0, stance = MID, techRoll = -1;

  bool recover(Fighter& f, const Plat& g, Intent& in);
  bool defend(Fighter& f, Fighter& o, Intent& in);
  void duringAttack(Fighter& f, Intent& in);
  void neutral(Fighter& f, Fighter& o, const Plat& g, Intent& in);
};
