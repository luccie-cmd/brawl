// Particles, impact rings, slash arcs, KO beams, popup text, screen shake and flash.
#pragma once
#include <string>
#include <vector>
#include "../core/color.h"
#include "camera.h"

class Effects {
 public:
  float shake = 0, flash = 0;
  Col flashCol = WHITE;

  void addShake(float v) { if (v > shake) shake = v; }
  void flashScreen(float a, Col c = WHITE) { if (a > flash) flash = a; flashCol = c; }
  void sparks(float x, float y, float dirX, int n, Col c, float speed = 10, float spread = 1.1f);
  void burst(float x, float y, int n, Col c, float speed = 8);
  void dust(float x, float y, int n, float dir = 0);
  void launchTrail(float x, float y, float vx, float vy, Col team);  // per tick while flying
  void ring(float x, float y, Col c, float r0, float r1, int life, float w = 4);
  void slash(float x, float y, int dir, int facing, bool heavy);
  void koBlast(float x, float y, float ang, Col c);
  void text(float x, float y, const std::string& s, Col c, float size = 28);

  void update();
  void draw() const;
  void drawScreen(const View& v) const;

 private:
  enum Kind { STREAK, DUST, RING, SLASH, BEAM };
  struct P {
    Kind k; float x, y, vx = 0, vy = 0; float life = 0, max = 1; Col c = WHITE;
    float w = 2, g = 0, r = 0, r0 = 0, r1 = 0, ang = 0, len = 0;
  };
  struct T { float x, y; std::string s; Col c; float size; int life, max; };
  std::vector<P> parts;
  std::vector<T> texts;
  void add(const P& p) { if (parts.size() < 800) parts.push_back(p); }
};
