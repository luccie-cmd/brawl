// Stage select with live animated stage previews.
#include <cmath>
#include "../core/audio.h"
#include "../core/input.h"
#include "screens.h"
#include "widgets.h"

namespace {
constexpr int COLS = 3;  // stage grid: 3 per row
}

void StageScreen::enter(App& app) { sel = app.cfg.stage; t = 0; }

void StageScreen::update(App& app) {
  t++;
  if (In::anyNav(In::L) >= 0) { sel = (sel + NSTAGES - 1) % NSTAGES; Audio::ui(); }
  if (In::anyNav(In::R) >= 0) { sel = (sel + 1) % NSTAGES; Audio::ui(); }
  if (In::anyNav(In::U) >= 0 || In::anyNav(In::D) >= 0) { sel = (sel + COLS) % NSTAGES; Audio::ui(); }
  if (In::anyPressed(In::CONFIRM) >= 0 && t > 5) {
    Audio::confirm();
    app.cfg.stage = sel;
    app.startMatch();
    return;
  }
  if (In::anyPressed(In::BACK) >= 0) { Audio::back(); app.go(ScreenId::Select); }
}

void StageScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, sel);
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("CHOOSE THE BATTLEFIELD", cx, v.y + v.h * 0.1f, 54 * s, 4 * s);
  float cw = 400 * s, ch = 210 * s, gap = 36 * s, rowH = ch + 100 * s;
  float x0 = cx - (COLS * cw + (COLS - 1) * gap) / 2, top = v.y + v.h * 0.18f;
  for (int i = 0; i < NSTAGES; i++) {
    float x = x0 + (i % COLS) * (cw + gap), y0 = top + (i / COLS) * rowH;
    bool on = i == sel;
    float y = y0 + (on ? -10 * s : 0);
    if (on) {
      D::save(); D::additive(true);
      for (int k = 1; k <= 4; k++) D::roundRect(x - k * 6, y - k * 6, cw + k * 12, ch + k * 12, 16 * s + k * 6, Paint(rgb255(255, 184, 90, 0.06f)));
      D::restore();
    }
    View card{x, y, cw, ch};
    D::scissor(x, y, cw, ch);
    UI::stageScene(thumbs[i], STAGES[i], card, std::sin((app.frame + i * 300) * 0.003f) * 120, -170, 0.56f, app.frame);
    D::resetTransform();
    if (!on) D::rect(x, y, cw, ch, withA(BLACK, 0.45f));
    D::noScissor();
    D::roundRectStroke(x, y, cw, ch, 16 * s, on ? 3.f : 1.5f, on ? hex(0xffe2a8) : withA(WHITE, 0.15f));
    UI::text(STAGES[i].name, x + cw / 2, y0 + ch + 36 * s, 26 * s, on ? WHITE : withA(WHITE, 0.6f), CENTER, 0.15f);
    UI::text(STAGES[i].sub, x + cw / 2, y0 + ch + 64 * s, 13 * s, on ? hex(0xf1c46a) : withA(WHITE, 0.4f), CENTER, 0.13f);
  }
  UI::hint("ARROWS CHOOSE     A / ENTER FIGHT     B / ESC BACK", v);
}
