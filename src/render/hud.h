// In-match HUD: player panels (damage colour, stocks, weapon), combo counter, off-screen bubbles, countdown.
#pragma once
#include "../core/color.h"
#include "camera.h"

class Game;

namespace HUD {
Col dmgColor(float pct);
void draw(Game& g, const View& v);
}  // namespace HUD
