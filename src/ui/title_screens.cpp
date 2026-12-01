// Title, mode menu and how-to-play screens.
#include <cmath>
#include <string>
#include <vector>
#include "../core/audio.h"
#include "../core/bindings.h"
#include "../core/input.h"
#include "../gfx/font.h"
#include "screens.h"
#include "widgets.h"

namespace {
const char* LEVELS[3] = {"SQUIRE", "KNIGHT", "WARLORD"};
float scaleOf(const View& v) { return std::fmin(v.w / 1600.f, v.h / 900.f); }
}  // namespace

void TitleScreen::enter(App&) { t = 0; }
void TitleScreen::update(App& app) {
  t++;
  int id = In::anyPressed(In::CONFIRM);
  if (id < 0) id = In::anyPressed(In::START);
  if (id >= 0 && t > 10) { Audio::confirm(); app.owner = id; app.go(ScreenId::Mode); return; }
  if (In::pressed(0, In::BACK) && t > 10) app.quit = true;
}
void TitleScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 0);
  float s = scaleOf(v), cx = v.x + v.w / 2;
  UI::title("IRONVOW", cx, v.y + v.h * 0.36f, 190 * s, 14 * s);
  UI::text("A STANCE BRAWLER", cx, v.y + v.h * 0.36f + 120 * s, 26 * s, hex(0xe9d7b4), CENTER, 0.12f);
  float a = 0.45f + 0.55f * std::fabs(std::sin(t * 0.05f));
  UI::text("PRESS A / ENTER", cx, v.y + v.h * 0.7f, 30 * s, rgb255(255, 240, 210, a), CENTER, 0.14f);
  int pads = In::padCount();
  std::string ps = pads ? std::to_string(pads) + (pads > 1 ? " CONTROLLERS DETECTED" : " CONTROLLER DETECTED")
                        : "NO CONTROLLER DETECTED - KEYBOARD READY";
  UI::text(ps, cx, v.y + v.h * 0.7f + 44 * s, 18 * s, withA(WHITE, 0.5f));
  UI::hint(Audio::enabled() ? "ESC TO QUIT   -   F11 FULLSCREEN" : "ESC TO QUIT   -   F11 FULLSCREEN   -   (NO AUDIO PLAYER FOUND)", v);
}

std::vector<ModeScreen::Item> ModeScreen::items(App& app) {
  return {
      {"VERSUS CPU", std::string("OPPONENT: ") + LEVELS[app.cfg.level] + "   < >"},
      {"LOCAL VERSUS", "TWO PLAYERS - CONTROLLERS OR SHARED KEYBOARD"},
      {"ONLINE", "HOST OR JOIN A MATCH OVER THE NETWORK"},
      {"STOCKS: " + std::to_string(app.cfg.stocks), "< > TO CHANGE"},
      {"CONTROLS", "REBIND KEYBOARD AND CONTROLLER"},
      {"HOW TO PLAY", "THE ART OF THE DUEL"},
      {"QUIT", "RETURN TO DESKTOP"},
  };
}
void ModeScreen::enter(App&) { sel = 0; }
void ModeScreen::update(App& app) {
  int n = (int)items(app).size();
  if (In::anyNav(In::U) >= 0) { sel = (sel + n - 1) % n; Audio::ui(); }
  if (In::anyNav(In::D) >= 0) { sel = (sel + 1) % n; Audio::ui(); }
  int dx = (In::anyNav(In::R) >= 0 ? 1 : 0) - (In::anyNav(In::L) >= 0 ? 1 : 0);
  if (dx && sel == 0) { app.cfg.level = (app.cfg.level + dx + 3) % 3; Audio::ui(); }
  if (dx && sel == 3) { app.cfg.stocks = std::max(1, std::min(5, app.cfg.stocks + dx)); Audio::ui(); }
  int id = In::anyPressed(In::CONFIRM);
  if (id >= 0) {
    if (sel <= 1) { Audio::confirm(); app.owner = id; app.mode = sel; app.go(ScreenId::Select); return; }
    if (sel == 2) { Audio::confirm(); app.owner = id; app.go(ScreenId::Online); return; }
    if (sel == 3) { app.cfg.stocks = app.cfg.stocks % 5 + 1; Audio::ui(); }
    if (sel == 4) { Audio::confirm(); app.go(ScreenId::Controls); return; }
    if (sel == 5) { Audio::confirm(); app.go(ScreenId::Help); return; }
    if (sel == 6) { app.quit = true; return; }
  }
  if (In::anyPressed(In::BACK) >= 0) { Audio::back(); app.go(ScreenId::Title); }
}
void ModeScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 0);
  float s = scaleOf(v), cx = v.x + v.w / 2;
  UI::title("IRONVOW", cx, v.y + v.h * 0.15f, 100 * s, 8 * s);
  auto it = items(app);
  float bw = 560 * s, bh = 64 * s;
  for (size_t i = 0; i < it.size(); i++)
    UI::button(it[i].label, cx - bw / 2, v.y + v.h * 0.25f + i * (bh + 11 * s), bw, bh, (int)i == sel, it[i].sub);
  UI::hint("MOVE: STICK / D-PAD / ARROWS     SELECT: A / ENTER     BACK: B / ESC", v);
}

namespace {
using Rows = std::vector<std::pair<std::string, std::string>>;
Rows padRows() {
  auto n = [](int b) { return Bind::names(Bind::PAD, b); };
  return {{"LEFT STICK / D-PAD", "MOVE"}, {n(In::JUMP), "JUMP (DOWN + JUMP: DROP)"}, {n(In::LIGHT), "LIGHT ATTACK"},
          {n(In::HEAVY), "HEAVY / PARRY"}, {n(In::DODGE), "DODGE - AIR DASH - FEINT"}, {n(In::GB), "GUARD BREAK"},
          {n(In::GUARD), "GUARD MODE (HOLD)"}, {"RIGHT STICK", "STANCE UP / SIDE / DOWN"}, {n(In::START), "PAUSE"}};
}
Rows keyRows() {
  auto n = [](int b) { return Bind::names(Bind::KB1, b); };
  return {{n(In::L) + "  " + n(In::R), "MOVE"}, {n(In::JUMP), "JUMP (DOWN + JUMP: DROP)"},
          {n(In::LIGHT), "LIGHT ATTACK"}, {n(In::HEAVY), "HEAVY / PARRY"}, {n(In::DODGE), "DODGE - FEINT"},
          {n(In::GB), "GUARD BREAK"}, {n(In::GUARD), "GUARD MODE (HOLD)"},
          {n(In::U) + " / NONE / " + n(In::D), "HIGH / MID / LOW"}, {"ESC", "PAUSE"}};
}
const char* RULES[] = {
    "Your stance (high, mid, low) shows as three arcs above you. Attacks come from your stance.",
    "Hold guard to block attacks from the direction you guard. Read the red arc above your foe.",
    "Parry: press heavy in the matching stance just before a hit lands (the arc flashes).",
    "Guard break beats turtling. Tap guard break as you are grabbed to counter it.",
    "Feint a heavy with dodge or guard break to bait parries. Attacks bounce guard breaks.",
    "Everything costs stamina. Exhausted fighters are slow and take extra damage.",
    "Damage raises knockback. Launch your rival off the screen to take a stock.",
};
}  // namespace

void HelpScreen::update(App& app) {
  if (In::anyPressed(In::BACK) >= 0 || In::anyPressed(In::CONFIRM) >= 0) { Audio::back(); app.go(ScreenId::Mode); }
}
void HelpScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 1);
  float s = scaleOf(v), cx = v.x + v.w / 2;
  UI::title("THE ART OF THE DUEL", cx, v.y + v.h * 0.09f, 58 * s, 4 * s);
  float cw = 470 * s, ch = 480 * s, top = v.y + v.h * 0.17f;
  struct Col2 { float x; const char* head; Rows rows; };
  Col2 cols[2] = {{cx - cw * 1.55f, "CONTROLLER", padRows()}, {cx - cw / 2, "KEYBOARD P1", keyRows()}};
  for (auto& c : cols) {
    UI::panel(c.x, top, cw, ch, withA(WHITE, 0.1f));
    UI::text(c.head, c.x + cw / 2, top + 34 * s, 24 * s, hex(0xf1c46a), CENTER, 0.15f);
    for (size_t i = 0; i < c.rows.size(); i++) {
      float y = top + 84 * s + i * 43 * s;
      UI::text(c.rows[i].first, c.x + 22 * s, y, 17 * s, WHITE, LEFT, 0.14f);
      UI::text(c.rows[i].second, c.x + cw - 22 * s, y, 14 * s, withA(WHITE, 0.7f), RIGHT, 0.12f);
    }
  }
  float rx = cx + cw * 0.55f, rw = cw;
  UI::panel(rx, top, rw, ch, withA(WHITE, 0.1f));
  UI::text("RULES OF STEEL", rx + rw / 2, top + 34 * s, 24 * s, hex(0xf1c46a), CENTER, 0.15f);
  float y = top + 76 * s, px = 13 * s;
  for (const char* r : RULES) {
    std::string line, word, src = r;
    src += ' ';
    for (char ch : src) {
      if (ch != ' ') { word += ch; continue; }
      std::string test = line.empty() ? word : line + " " + word;
      if (Txt::width(test, px) > rw - 44 * s) { UI::text(line, rx + 22 * s, y, px, withA(WHITE, 0.85f), LEFT, 0.12f); y += 20 * s; line = word; }
      else line = test;
      word.clear();
    }
    UI::text(line, rx + 22 * s, y, px, withA(WHITE, 0.85f), LEFT, 0.12f);
    y += 32 * s;
  }
  UI::hint("PRESS B / ESC TO RETURN   -   REBIND KEYS IN MAIN MENU > CONTROLS", v);
}
