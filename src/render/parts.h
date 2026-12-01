// Body parts: verlet cape, torso armor, helmets and pauldrons.
#pragma once
#include "../game/fighter.h"

namespace Parts {
void tickCape(Fighter& f, const Pose& P);
void drawCape(const Fighter& f, float alpha);
void drawTorso(const Fighter& f, const Pose& P, float shY);
void drawHead(const Fighter& f, float hx, float hy);
void drawPauldron(const Fighter& f, float x, float y);
}  // namespace Parts
