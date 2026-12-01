// Framing camera: zooms to keep every fighter (and the stage) in view.
#pragma once
#include <vector>
#include "../game/fighter.h"

// Screen-space rectangle that a scene is rendered into.
struct View { float x = 0, y = 0, w = 1600, h = 900; };

class Camera {
 public:
  float x = 0, y = -170, z = 0.7f, W = 1600, H = 900, sx = 0, sy = 0;
  bool init = false;

  void update(const std::vector<Fighter>& fighters, float shake);
  void apply(const View& v) const;
  Vec2 toScreen(float wx, float wy) const;
};
