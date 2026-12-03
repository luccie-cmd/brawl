// Hit detection, damage and knockback.
#pragma once
#include "fighter.h"

class Game;

namespace Combat {
// Knockback at `pct` damage. The (1 + pct/100) term makes it accelerate: x2 at
// 100, x3 at 200 - badly hurt fighters get sent flying.
float knockback(float base, float growth, float pct, float weight);
constexpr float LAUNCH_KB = 18;  // at/above this a fighter is "launched": low drag, tumbling flight
int hitstun(float kb, int minStun);

Rect hitbox(const Fighter& f, const Move& m, float x, float y, int facing);
void check(Game& g);
void launch(Fighter& f, float kb, float angDeg, float dirX, int minStun);
// Shared by attacks and thrown weapons.
void strike(Game& g, Fighter& att, Fighter& def, float dmg, float base, float growth, float ang, int stun, int dirX,
            float hy, int pose, bool heavy);
}  // namespace Combat
