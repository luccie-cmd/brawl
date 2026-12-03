// Fighter actions: attacks (with gravity cancels and charged signatures), dodges and dashes.
#pragma once
#include "fighter.h"

namespace Actions {
// Picks the move from the held direction. False if none is available right now.
// With `combo`, moves that already landed in the current combo are refused.
bool startAttack(Fighter& f, bool heavy, bool gravityCancel, bool combo = false);
bool canCombo(const Fighter& f);  // a light attack landed and its recovery can be cancelled
void updAttack(Fighter& f);
bool startDodge(Fighter& f);
void updDodge(Fighter& f);
}  // namespace Actions
