// Hit detection and the stance rules: block, parry, guard break, throw, knockback.
#pragma once
#include "fighter.h"

class Game;

namespace Combat {
// Knockback at `pct` damage. The (1 + pct/100) term makes it accelerate: x2 at
// 100%, x3 at 200% - fighters at high damage get sent flying.
float knockback(float base, float growth, float pct, float weight);
constexpr float LAUNCH_KB = 18;  // at/above this a fighter is "launched": low drag, tumbling flight

Rect hitbox(const Fighter& f);
void check(Game& g);
void resolve(Fighter& att, Fighter& def, Game& g);
void launch(Fighter& f, float kb, float angDeg, float dirX);
bool tryParry(Fighter& def, Fighter* att);
void tryGrab(Fighter& att, Fighter* def);
void techGrab(Fighter& att, Fighter& def);
void throwTarget(Fighter& att, Fighter& def, int dir);
}  // namespace Combat
