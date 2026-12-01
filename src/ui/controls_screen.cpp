// Controls screen: pick a device tab, select an action, press a new key / button.
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include "../core/audio.h"
#include "../core/bindings.h"
#include "../core/input.h"
#include "screens.h"
#include "widgets.h"

namespace {
const char* TABS[Bind::NPROF] = {"KEYBOARD P1", "KEYBOARD P2", "CONTROLLER"};
int rowCount(int tab) { return (int)Bind::actions(tab).size() + 2; }  // + reset, back
}  // namespace

void ControlsScreen::enter(App&) { sel = 0; capturing = false; msgT = 0; }

void ControlsScreen::finishCapture(int code) {
  const Bind::Action& a = Bind::actions(tab)[sel];
  Bind::set(tab, a.btn, code);
  Bind::save();
  capturing = false;
  msg = std::string(a.label) + " = " + Bind::codeName(tab, code);
  msgT = 150;
  Audio::confirm();
}

void ControlsScreen::update(App& app) {
  if (msgT > 0) msgT--;
  if (capturing) {
    capT++;
    int key = In::capturedKey();
    if (key == GLFW_KEY_ESCAPE || capT > 600) { capturing = false; Audio::back(); return; }
    if (tab != Bind::PAD) {
      if (key < 0) return;
      if (Bind::reservedKey(key)) { msg = "ESC, ENTER AND F11 ARE RESERVED"; msgT = 120; Audio::back(); return; }
      finishCapture(key);
    } else {
      int c = In::capturedPad();
      if (c >= 0) finishCapture(c);
    }
    return;
  }

  int n = rowCount(tab);
  if (In::anyNav(In::U) >= 0) { sel = (sel + n - 1) % n; Audio::ui(); }
  if (In::anyNav(In::D) >= 0) { sel = (sel + 1) % n; Audio::ui(); }
  int dx = (In::anyNav(In::R) >= 0 ? 1 : 0) - (In::anyNav(In::L) >= 0 ? 1 : 0);
  if (dx) {
    tab = (tab + dx + Bind::NPROF) % Bind::NPROF;
    sel = std::min(sel, rowCount(tab) - 1);
    Audio::ui();
  }
  if (In::anyPressed(In::BACK) >= 0) { Audio::back(); app.go(ScreenId::Mode); return; }
  if (In::anyPressed(In::CONFIRM) < 0) return;

  int nAct = (int)Bind::actions(tab).size();
  if (sel < nAct) {
    if (tab == Bind::PAD && In::padCount() == 0) { msg = "CONNECT A CONTROLLER FIRST"; msgT = 120; Audio::back(); return; }
    capturing = true; capT = 0; Audio::ui();
  } else if (sel == nAct) {
    Bind::resetDefaults(tab);
    Bind::save();
    msg = std::string(TABS[tab]) + " RESET TO DEFAULTS"; msgT = 150;
    Audio::confirm();
  } else {
    Audio::back();
    app.go(ScreenId::Mode);
  }
}

void ControlsScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 2);
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("CONTROLS", cx, v.y + v.h * 0.08f, 64 * s, 6 * s);

  float tw = 300 * s, th = 52 * s, ty = v.y + v.h * 0.15f;
  for (int i = 0; i < Bind::NPROF; i++)
    UI::button(TABS[i], cx + (i - 1) * (tw + 20 * s) - tw / 2, ty, tw, th, i == tab);

  const auto& acts = Bind::actions(tab);
  float pw = 820 * s, rh = 40 * s, px = cx - pw / 2, py = ty + th + 22 * s;
  float ph = acts.size() * rh + 24 * s;
  UI::panel(px, py, pw, ph, withA(WHITE, 0.1f), 14 * s);
  for (size_t i = 0; i < acts.size(); i++) {
    float y = py + 12 * s + i * rh;
    bool on = (int)i == sel;
    if (on) D::roundRect(px + 8 * s, y + 2 * s, pw - 16 * s, rh - 4 * s, 8 * s, Paint(rgb255(241, 196, 106, 0.18f)));
    UI::text(acts[i].label, px + 28 * s, y + rh / 2, 17 * s, on ? WHITE : withA(WHITE, 0.75f), LEFT, 0.14f);
    if (on && capturing) {
      float al = 0.5f + 0.5f * std::fabs(std::sin(capT * 0.12f));
      const char* p = tab == Bind::PAD ? "PRESS A BUTTON...   (ESC CANCELS)" : "PRESS A KEY...   (ESC CANCELS)";
      UI::text(p, px + pw - 28 * s, y + rh / 2, 16 * s, rgb255(255, 230, 150, al), RIGHT, 0.14f);
    } else {
      UI::text(Bind::names(tab, acts[i].btn), px + pw - 28 * s, y + rh / 2, 18 * s,
               on ? hex(0xffd76a) : hex(0xf1c46a), RIGHT, 0.15f);
    }
  }

  int nAct = (int)acts.size();
  float bw = 360 * s, bh = 50 * s, by = py + ph + 18 * s;
  UI::button("RESET DEFAULTS", cx - bw - 10 * s, by, bw, bh, sel == nAct);
  UI::button("BACK", cx + 10 * s, by, bw, bh, sel == nAct + 1);

  if (msgT > 0) UI::text(msg, cx, by + bh + 30 * s, 18 * s, withA(hex(0x7dffa0), std::fmin(1.f, msgT / 30.f)), CENTER, 0.14f);
  else if (tab == Bind::PAD) UI::text("STICKS AND D-PAD ALWAYS MOVE - RIGHT STICK SETS STANCE", cx, by + bh + 30 * s, 14 * s, withA(WHITE, 0.5f));
  else UI::text("MENUS ALWAYS ACCEPT ENTER / ESC (P2: NUM ENTER / NUM .)", cx, by + bh + 30 * s, 14 * s, withA(WHITE, 0.5f));
  UI::hint("UP / DOWN SELECT     LEFT / RIGHT SWITCH DEVICE     A / ENTER REBIND     B / ESC BACK", v);
}
