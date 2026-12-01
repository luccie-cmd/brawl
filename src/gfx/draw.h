// Canvas-like immediate 2D renderer on top of batched GL triangles.
// Coordinates are logical window units; a 2D affine transform stack mirrors
// CanvasRenderingContext2D (setTransform / translate / scale / rotate).
#pragma once
#include <vector>
#include "../core/color.h"

struct Paint {
  enum Kind { Solid, Linear, Radial };
  Kind kind = Solid;
  Col c0, cm, c1;
  bool mid = false;
  Vec2 p0, p1;
  float r = 1;
  Paint() = default;
  Paint(Col c) : kind(Solid), c0(c), cm(c), c1(c) {}
  static Paint linear(Vec2 a, Vec2 b, Col ca, Col cb);
  static Paint linear3(Vec2 a, Vec2 b, Col ca, Col cm, Col cb);
  static Paint radial(Vec2 c, float r, Col inner, Col outer);
  Col at(Vec2 p) const;
};

struct Path {
  std::vector<Vec2> pts;
  Path& move(float x, float y) { pts.clear(); pts.push_back({x, y}); return *this; }
  Path& line(float x, float y) { pts.push_back({x, y}); return *this; }
  Path& quad(float cx, float cy, float x, float y, int seg = 10);
  Path& cubic(float ax, float ay, float bx, float by, float x, float y, int seg = 14);
  Path& arc(float cx, float cy, float r, float a0, float a1, int seg = 16);
  Path& ellipse(float cx, float cy, float rx, float ry, float rot, float a0, float a1, int seg = 20);
};

enum Align { LEFT, CENTER, RIGHT };

namespace D {
void init();
void beginFrame(int fbw, int fbh, float W, float H);
void endFrame();
void flush();
void additive(bool on);
void save();
void restore();
void setTransform(float a, float b, float c, float d, float e, float f);
void resetTransform();
void translate(float x, float y);
void scale(float sx, float sy);
void rotate(float r);
void setAlpha(float a);
float alpha();
void setTint(Col c, float amt);
float scaleFactor();
void scissor(float x, float y, float w, float h);
void noScissor();

void tri(Vec2 a, Vec2 b, Vec2 c, Col ca, Col cb, Col cc);
void quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Col ca, Col cb, Col cc, Col cd);
void rect(float x, float y, float w, float h, Col c);
void rectV(float x, float y, float w, float h, Col top, Col bot);
void rectH(float x, float y, float w, float h, Col left, Col right);
void rectStroke(float x, float y, float w, float h, float lw, Col c);
void circle(float x, float y, float r, Col c);
void radial(float x, float y, float r, Col inner, Col outer);
void annulus(float x, float y, float r0, float r1, Col c0, Col c1);
void ellipse(float x, float y, float rx, float ry, float rot, Col c);
void arc(float x, float y, float r, float a0, float a1, float w, Col c);
void line(float x0, float y0, float x1, float y1, float w, Col c, bool caps = true);
void line2(float x0, float y0, float x1, float y1, float w, Col c0, Col c1, bool caps = true);
void fill(const Path& p, const Paint& paint);
void stroke(const Path& p, float w, Col c, bool closed = false);
void strip(const Vec2* L, const Vec2* R, int n, Col top, Col bot);
Path roundRectPath(float x, float y, float w, float h, float r);
void roundRect(float x, float y, float w, float h, float r, const Paint& paint);
void roundRectStroke(float x, float y, float w, float h, float r, float lw, Col c);
}  // namespace D
