// Stance emblem (three guard arcs), attack telegraphs, player tags and ground shadows.
#pragma once
#include "../game/fighter.h"

namespace Indicator {
void drawShadow(const Fighter& f, const Stage& stage);
void draw(const Fighter& f, int frame);
}  // namespace Indicator
