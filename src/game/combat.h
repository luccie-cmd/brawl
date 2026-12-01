// Hit detection and the stance rules: block, parry, guard break, throw, knockback.
#pragma once
#include "fighter.h"

class Game;

namespace Combat {
Rect hitbox(const Fighter& f);
void check(Game& g);
void resolve(Fighter& att, Fighter& def, Game& g);
void launch(Fighter& f, float kb, float angDeg, float dirX);
bool tryParry(Fighter& def, Fighter* att);
void tryGrab(Fighter& att, Fighter* def);
void techGrab(Fighter& att, Fighter& def);
void throwTarget(Fighter& att, Fighter& def, int dir);
}  // namespace Combat
