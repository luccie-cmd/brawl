// Runtime stage collision geometry built from a StageDef.
#pragma once
#include <vector>
#include "data.h"

struct Plat {
  float x, y, w, h;
  bool soft;
};

struct Stage {
  const StageDef* def = nullptr;
  Plat ground{};
  std::vector<Plat> plats;  // ground first, then soft platforms
  float bl = 0, br = 0, bt = 0, bb = 0;
};

inline Stage makeStage(const StageDef& sd) {
  Stage s;
  s.def = &sd;
  s.ground = {sd.gx, sd.gy, sd.gw, sd.gh, false};
  s.plats.push_back(s.ground);
  for (int i = 0; i < sd.nplats; i++) s.plats.push_back({sd.plats[i].x, sd.plats[i].y, sd.plats[i].w, 16, true});
  s.bl = sd.bl; s.br = sd.br; s.bt = sd.bt; s.bb = sd.bb;
  return s;
}
