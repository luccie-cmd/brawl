// Stage art: parallax backgrounds, platforms, weather particles and color grading.
#pragma once
#include <vector>
#include "../game/stage.h"
#include "camera.h"

struct StageFx {
  struct Layer { std::vector<Vec2> pts; float f, base; uint32_t col; };
  struct Prop { float x, h, w, r; };
  struct Star { float x, y, r, tw; };
  struct Hill { float x, w, h; };
  struct Mote { float x, y, vx, vy, life, max, r, ph; bool leaf; };
  const StageDef* sd = nullptr;
  std::vector<Layer> layers;
  std::vector<Prop> props;
  std::vector<Star> stars;
  std::vector<float> rocks;
  std::vector<Hill> fg;
  std::vector<Mote> parts;
  bool seeded = false;
};

namespace SR {
StageFx create(const StageDef& sd);
void layerTf(const Camera& cam, float f, const View& v);
void drawBack(const StageFx& st, const Camera& cam, const View& v, int t);
void drawPlatforms(const StageFx& st, const Stage& stage, int t);
void update(StageFx& st, const Camera& cam);
void drawFront(const StageFx& st, const Camera& cam, const View& v, int t);
void drawGrade(const StageFx& st, const View& v);
}  // namespace SR
