// Shared gameplay enums and the per-tick input intent.
#pragma once

enum class St { Normal, Attack, Dodge, GB, Grabbing, Grabbed, Hitstun, Blockstun, Stagger, Parry, Dead };
enum Dir { HIGH = 0, MID = 1, LOW = 2 };

struct Intent {
  float mx = 0, my = 0;
  bool jump = false, light = false, heavy = false, dodge = false, gb = false;
  bool guard = false, downP = false;
  int stance = -1;  // -1 = unchanged, else Dir
};

enum class Ev {
  Jump, Land, GroundBounce, Windup, Swing, Dodge, Hit, Block, Parry,
  Grab, Tech, Throw, Bounce, Feint, Exhaust, Respawn, KO, GBStart
};

struct Fighter;
struct EvData {
  bool ground = false, air = false, heavy = false;
  float v = 0, kb = 0, x = 0, y = 0;
  int dir = MID;
  Fighter* att = nullptr;
};
