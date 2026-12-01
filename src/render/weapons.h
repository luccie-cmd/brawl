// Weapon art (local space: origin = grip, +x toward the tip) and swing trails.
#pragma once
#include "../game/fighter.h"

namespace Weapons {
float len(const CharDef& d);
void draw(const CharDef& d, bool glint);
void drawTrail(const Fighter& f);
}  // namespace Weapons
