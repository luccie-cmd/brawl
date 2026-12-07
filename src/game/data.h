// Static roster, move and stage definitions. Frame data in 60 Hz ticks, knockback in px/tick.
#pragma once
#include <cstdint>
#include "types.h"

enum CharId { ALDRIC = 0, HROKA = 1, ISOLDE = 2, KORVAN = 3, SABLE = 4, EIRA = 5, OKARU = 6, VESPERA = 7 };

struct Move {
  int startup, active, recovery;
  float dmg, base, growth, ang;  // launch angle in degrees, negative = spike
  int stun;                      // minimum hitstun (combo starters)
  float x0, y0, x1, y1;          // hitbox relative to the feet; +x is forward
  float vx, vy;                  // self motion when the attack comes out
  int pose;                      // Dir
};

struct CharDef {
  CharId id;
  const char *name, *title, *desc;
  Weapon weapons[2];
  int str, dex, def, spd;  // 1-10, always 22 in total
  float height, bulk;
  uint32_t armor, dark, trim, cloth, visor;
  float speed() const { return 6.f + 0.35f * spd; }
  float airSpeed() const { return 5.6f + 0.3f * spd; }
  float weight() const { return 0.8f + 0.04f * def; }
  float power() const { return 0.85f + 0.03f * str; }
};

enum class Theme { Keep, Frost, Temple, Dunes, Forge, Astral };
struct PlatDef { float x, y, w; };

struct StageDef {
  const char *name, *sub;
  uint32_t seed;
  Theme theme;
  float gx, gy, gw, gh;
  PlatDef plats[3];
  int nplats;
  float bl, br, bt, bb;
  float spawn[2][2];
  uint32_t sky[4];
  float sunX, sunY, sunR;
  uint32_t sunCol;
  bool moon;
  uint32_t mount[3];
  uint32_t fog;
  float horizon;
  uint32_t stone, top, rock, grade;
};

constexpr int NCHARS = 8;
constexpr int NSTAGES = 6;
extern const CharDef CHARS[NCHARS];
extern const StageDef STAGES[NSTAGES];

const char* weaponName(Weapon w);
const Move& moveFor(const CharDef& d, Weapon w, int slot);
