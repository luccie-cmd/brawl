// Shared gameplay enums and the per-tick input intent.
#pragma once
#include <cstdint>

enum class St : int32_t { Normal, Attack, Dodge, Hitstun, Blockstun, Stagger, Flourish, Break, Grabbing, Grabbed, Dead };
enum class Weapon : int32_t { Sword, Axe, Glaive, Maul, Saber, Greatsword };
constexpr int NWEAPONS = 6;

// Swing shapes used by animation and hit effects.
enum Dir { HIGH = 0, MID = 1, LOW = 2, DOWN = 3, RISE = 4, NDIRS = 5 };

// Every attack a fighter has. Ground and air versions share the light button;
// heavy is a signature on the ground, a recovery / ground pound in the air.
enum Slot { NLIGHT, SLIGHT, DLIGHT, NAIR, SAIR, DAIR, RECOVERY, GPOUND, NSIG, SSIG, DSIG, NSLOTS };

struct Intent {
  float mx = 0, my = 0;
  bool jump = false, light = false, heavy = false, dodge = false, gb = false;
  bool guard = false;      // held; my picks the direction
  bool downP = false;      // drop through a soft platform
  bool heavyHeld = false;  // charges a signature
};

enum class Ev { Jump, WallJump, Land, GroundBounce, Swing, Dodge, Dash, Hit, Block, Parry, BreakStart, Grab, Tech, Bounce, Feint, Swap, Respawn, KO };

struct Fighter;
struct EvData {
  bool ground = false, air = false, heavy = false;
  float v = 0, kb = 0, x = 0, y = 0;
  int dir = MID;
  Fighter* att = nullptr;
};
