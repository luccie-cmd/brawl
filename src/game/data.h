// Static roster + stage definitions. Frame data in 60 Hz ticks, knockback in px/tick.
#pragma once
#include <cstdint>

enum class Weapon { Sword, Axe, Glaive, Maul, Saber, Greatsword };
enum CharId { ALDRIC = 0, HROKA = 1, ISOLDE = 2, KORVAN = 3, SABLE = 4, EIRA = 5 };

struct AtkData {
  int windup, active, recovery;
  float dmg, base, growth, stam, lunge;
};

struct CharDef {
  CharId id;
  const char *name, *title, *desc;
  Weapon weapon;
  float speed, airSpeed, accel, weight, jumpV;
  int jumps;
  float reach, height, bulk;
  AtkData light, heavy;
  uint32_t armor, dark, trim, cloth, visor;
  int power, spd, rch;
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

constexpr int NCHARS = 6;
constexpr int NSTAGES = 6;
extern const CharDef CHARS[NCHARS];
extern const StageDef STAGES[NSTAGES];
