// Weapon drops: crates of steel that fall from the sky, get picked up and thrown.
#pragma once
#include <cstdint>

class Game;
struct Fighter;

struct Item {
  enum Kind : int32_t { None, Falling, Resting, Thrown };
  int32_t kind = None, which = 0;  // which of the champion's two weapons it becomes
  int32_t owner = 0, t = 0, life = 0;
  float x = 0, y = 0, vx = 0, vy = 0;
};
constexpr int NITEMS = 4;

namespace Items {
void update(Game& g);
bool pickUp(Game& g, Fighter& f);
bool pickOrToss(Game& g, Fighter& f);  // unarmed: pick up, armed: throw
}  // namespace Items
