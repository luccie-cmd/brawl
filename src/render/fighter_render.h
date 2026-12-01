// Draws a fighter from its pose: two-bone IK limbs, layered armor, weapon, trail.
#pragma once
#include "../game/fighter.h"

namespace FR {
void tick(Fighter& f);                // per fixed tick: pose, trail, cape
void draw(const Fighter& f);          // world space
void preview(const Fighter& f, float x, float y, float s);  // fighter at (0,0) drawn at screen x,y
}  // namespace FR
