// Procedural animation: turns fighter state into a skeletal pose each tick.
#pragma once
#include "../game/fighter.h"

namespace PoseSys {
Pose compute(Fighter& f);  // fixed-rate tick only (smooths into f.anim)
Vec2 toWorld(const Fighter& f, const Pose& P, Vec2 pt, bool upper);
Vec2 weaponPoint(const Fighter& f, const Pose& P, float dist);
}  // namespace PoseSys
