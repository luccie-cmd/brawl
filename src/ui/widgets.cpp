#include "widgets.h"
#include <cmath>
#include "../gfx/font.h"
#include "../render/stage_render.h"

namespace UI {
void stageScene(Backdrop& b, const StageDef& sd, const View& v, float camX, float camY, float zoom, int t) {
  if (!b.ready) { b.st = SR::create(sd); b.stage = makeStage(sd); b.ready = true; }
  b.cam.W = v.w; b.cam.H = v.h;
  b.cam.x = camX; b.cam.y = camY; b.cam.z = v.h / 900.f * zoom;
  SR::update(b.st, b.cam);
  SR::drawBack(b.st, b.cam, v, t);
  b.cam.apply(v);
  SR::drawPlatforms(b.st, b.stage, t);
  SR::drawFront(b.st, b.cam, v, t);
  SR::drawGrade(b.st, v);
}

void backdrop(App& app, const View& v, int stageIdx, bool dim) {
  stageScene(app.bg[stageIdx], STAGES[stageIdx], v, std::sin(app.frame * 0.002f) * 260, -230, 0.62f, app.frame);
  D::resetTransform();
  if (dim) D::rect(v.x, v.y, v.w, v.h, rgb255(6, 4, 10, 0.45f));
}

void title(const std::string& s, float x, float y, float px, float spacing) {
  TextStyle ts;
  ts.px = px; ts.grad = true; ts.col = hex(0xfff6dc); ts.col2 = hex(0xb8742e);
  ts.weight = 0.15f; ts.spacing = spacing;
  ts.outline = rgb255(10, 6, 12, 0.95f); ts.outlineW = std::fmax(2.f, px * 0.035f);
  ts.glow = hex(0xffb85a); ts.glowR = px * 0.35f;
  Txt::draw(s, x, y, ts);
}

void text(const std::string& s, float x, float y, float px, Col c, Align a, float weight) {
  Txt::simple(s, x, y, px, c, a, weight);
}

void panel(float x, float y, float w, float h, Col border, float r) {
  D::roundRect(x, y, w, h, r, Paint::linear({0, y}, {0, y + h}, rgb255(24, 18, 32, 0.88f), rgb255(8, 6, 12, 0.92f)));
  D::roundRectStroke(x, y, w, h, r, 2, border);
}

void button(const std::string& label, float x, float y, float w, float h, bool sel, const std::string& sub) {
  float r = h * 0.25f;
  if (sel) {
    D::save(); D::additive(true);
    for (int i = 1; i <= 3; i++) D::roundRect(x - i * 5, y - i * 5, w + i * 10, h + i * 10, r + i * 5, Paint(rgb255(255, 184, 90, 0.07f)));
    D::restore();
    D::roundRect(x, y, w, h, r, Paint::linear({x, 0}, {x + w, 0}, rgb255(241, 196, 106, 0.95f), rgb255(200, 110, 50, 0.95f)));
  } else {
    D::roundRect(x, y, w, h, r, Paint(rgb255(20, 15, 26, 0.8f)));
  }
  D::roundRectStroke(x, y, w, h, r, 2, sel ? hex(0xfff1c8) : withA(WHITE, 0.12f));
  Col fg = sel ? hex(0x1a0f08) : hex(0xe9e1d2);
  text(label, x + w / 2, y + h / 2 + (sub.empty() ? 0 : -h * 0.12f), h * 0.4f, fg, CENTER, 0.15f);
  if (!sub.empty()) {
    Col sc = sel ? rgb255(26, 15, 8, 0.8f) : rgb255(233, 225, 210, 0.55f);
    text(sub, x + w / 2, y + h * 0.76f, h * 0.22f, sc, CENTER, 0.13f);
  }
}

void hint(const std::string& s, const View& v) {
  text(s, v.x + v.w / 2, v.y + v.h - 28, std::fmax(14.f, v.h * 0.02f), withA(WHITE, 0.55f), CENTER, 0.13f);
}
}  // namespace UI
