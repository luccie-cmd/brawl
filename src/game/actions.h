// Fighter actions: attacks (with gravity cancels and charged signatures), dodges and dashes.
#pragma once
#include "fighter.h"

namespace Actions {
// Picks the move from the held direction. False if none is available right now.
bool startAttack(Fighter& f, bool heavy, bool gravityCancel);
void updAttack(Fighter& f);
bool startDodge(Fighter& f);
void updDodge(Fighter& f);
}  // namespace Actions
