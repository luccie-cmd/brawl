// Weapon art (local space: origin = grip, +x toward the tip) and swing trails.
#pragma once
#include "../game/fighter.h"

namespace Weapons {
float len(Weapon w);
void draw(Weapon w, const CharDef& d, bool glint);  // colours come from the champion
void drawTrail(const Fighter& f);
}  // namespace Weapons
