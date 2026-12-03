// Ground shadow and name tag for each fighter.
#pragma once
#include "../game/fighter.h"
namespace Indicator {
void drawShadow(const Fighter& f, const Stage& stage);
void draw(const Fighter& f);
}  // namespace Indicator
