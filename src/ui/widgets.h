// Shared menu drawing helpers.
#pragma once
#include <string>
#include "../gfx/draw.h"
#include "app.h"

namespace UI {
void backdrop(App& app, const View& v, int stageIdx, bool dim = true);
void stageScene(Backdrop& b, const StageDef& sd, const View& v, float camX, float camY, float zoom, int t);
void title(const std::string& s, float x, float y, float px, float spacing = 0);
void text(const std::string& s, float x, float y, float px, Col c, Align a = CENTER, float weight = 0.13f);
void panel(float x, float y, float w, float h, Col border, float r = 16);
void button(const std::string& label, float x, float y, float w, float h, bool selected, const std::string& sub = "");
void hint(const std::string& s, const View& v);
}  // namespace UI
