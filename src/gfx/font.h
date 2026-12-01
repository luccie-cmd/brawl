// Built-in vector stroke font (no font library). Text is rendered upper-case.
#pragma once
#include <string>
#include "draw.h"

struct TextStyle {
  float px = 20;           // nominal font size (cap height = px * 0.7)
  Col col = WHITE;
  Col col2 = WHITE;        // bottom color when grad = true
  bool grad = false;
  float weight = 0.13f;    // stroke width as a fraction of cap height
  Col outline{0, 0, 0, 0};
  float outlineW = 0;
  Align align = CENTER;
  float spacing = 0;       // extra px between glyphs
  Col glow{0, 0, 0, 0};
  float glowR = 0;
};

namespace Txt {
float width(const std::string& s, float px, float spacing = 0);
void draw(const std::string& s, float x, float y, const TextStyle& ts);
void simple(const std::string& s, float x, float y, float px, Col c, Align a = CENTER, float weight = 0.13f);
}  // namespace Txt
