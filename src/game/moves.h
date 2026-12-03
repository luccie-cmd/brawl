// Internal link between the weapon movesets and the per-champion signatures.
#pragma once
#include "data.h"

const Move& signatureFor(const CharDef& d, Weapon w, int which);  // 0 neutral, 1 side, 2 down
