// Fighter actions: attacks (chains + feints), dodges, guard breaks and grabs.
#pragma once
#include "fighter.h"

namespace Actions {
void startAttack(Fighter& f, bool heavy, const Intent& inp, Fighter* opp);
void updAttack(Fighter& f, const Intent& inp, Fighter* opp);
bool startDodge(Fighter& f, const Intent& inp, const Fighter* opp = nullptr);
void updDodge(Fighter& f);
void startGB(Fighter& f);
void updGB(Fighter& f, Fighter* opp);
void updGrabbing(Fighter& f, const Intent& inp);
void updGrabbed(Fighter& f);
}  // namespace Actions
