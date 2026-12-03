// Duelling rules: directional guard, parries, guard breaks and weapon swaps.
#pragma once
#include "fighter.h"

namespace Duel {
int zoneOf(const Move& m);           // which guard (HIGH / MID / LOW) stops this attack
int parryWindow(const Fighter& att);  // frames before the hit in which it can be parried
constexpr int GB_HIT = 8, GB_END = 32, TECH_WINDOW = 16;

void separate(Fighter& a, Fighter& b, const Stage& s);  // grounded duellists keep their distance
void updGuard(Fighter& f, const Fighter& opp);
bool block(Game& g, Fighter& att, Fighter& def);     // true if the attack was blocked
bool tryParry(Fighter& f, Fighter& att);
bool startBreakOrSwap(Fighter& f);                    // down + guard break swaps weapons
void startBreak(Fighter& f);
void updBreak(Fighter& f, Fighter& opp);
void updGrabbing(Fighter& f, Fighter& opp);
void updGrabbed(Fighter& f, Fighter& opp);
}  // namespace Duel
