// Ground shadow, name tag and guard / attack direction for each fighter.
#pragma once
#include "../game/fighter.h"
namespace Indicator {
void drawShadow(const Fighter& f, const Stage& stage);
void draw(const Fighter& f, int frame);
}  // namespace Indicator
