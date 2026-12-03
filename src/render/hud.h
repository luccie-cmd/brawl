// In-match HUD: player panels (crest, lives, heat plates, weapon), combo counter, off-screen bubbles, countdown.
#pragma once
#include "../core/color.h"
#include "camera.h"

class Game;

namespace HUD {
Col dmgColor(float pct);
void draw(Game& g, const View& v);
}  // namespace HUD
