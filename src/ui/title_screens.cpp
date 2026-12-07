// Title, mode menu and how-to-play screens.
#include <cmath>
#include <string>
#include <vector>
#include "../core/audio.h"
#include "../core/bindings.h"
#include "../core/input.h"
#include "../core/platform.h"
#include "../gfx/font.h"
#include "screens.h"
#include "widgets.h"

namespace {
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
  UI::text("DUEL.  PARRY.  RING OUT.", cx, v.y + v.h * 0.36f + 120 * s, 26 * s, hex(0xe9d7b4), CENTER, 0.12f);
  float a = 0.45f + 0.55f * std::fabs(std::sin(t * 0.05f));
  UI::text("PRESS A / ENTER", cx, v.y + v.h * 0.7f, 30 * s, rgb255(255, 240, 210, a), CENTER, 0.14f);
  int pads = In::padCount();
  bool touch = Platform::touch();
  std::string ps = pads ? std::to_string(pads) + (pads > 1 ? " CONTROLLERS DETECTED" : " CONTROLLER DETECTED")
                        : touch ? "TOUCH CONTROLS READY - CONTROLLERS WORK TOO" : "NO CONTROLLER DETECTED - KEYBOARD READY";
  UI::text(ps, cx, v.y + v.h * 0.7f + 44 * s, 18 * s, withA(WHITE, 0.5f));
  std::string quit = touch ? "BACK TO QUIT" : "ESC TO QUIT   -   F11 FULLSCREEN";
  UI::hint(Audio::enabled() ? quit : quit + "   -   (NO AUDIO PLAYER FOUND)", v);
}

std::vector<ModeScreen::Item> ModeScreen::items(App& app) {
  return {
      {"VERSUS CPU", std::string("DIFFICULTY: ") + aiLevelName(app.cfg.level) + "   < >"},
      {"LOCAL VERSUS", "TWO PLAYERS - CONTROLLERS OR SHARED KEYBOARD"},
      {"ONLINE", "QUICK MATCH OR PLAY A FRIEND WITH A ROOM CODE"},
      {"LIVES: " + std::to_string(app.cfg.stocks), "< > TO CHANGE"},
      {"CONTROLS", "REBIND KEYBOARD AND CONTROLLER"},
      {"HOW TO PLAY", "GUARD, PARRY, COMBO"},
      {"QUIT", Platform::touch() ? "CLOSE THE GAME" : "RETURN TO DESKTOP"},
  };
}
void ModeScreen::enter(App&) { sel = 0; }
void ModeScreen::update(App& app) {
  int n = (int)items(app).size();
  if (In::anyNav(In::U) >= 0) { sel = (sel + n - 1) % n; Audio::ui(); }
  if (In::anyNav(In::D) >= 0) { sel = (sel + 1) % n; Audio::ui(); }
  int dx = (In::anyNav(In::R) >= 0 ? 1 : 0) - (In::anyNav(In::L) >= 0 ? 1 : 0);
  if (dx && sel == 0) { app.cfg.level = (app.cfg.level + dx + AI_LEVELS) % AI_LEVELS; Audio::ui(); }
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
Rows rowsFor(int prof) {
  auto n = [&](int b) { return Bind::names(prof, b); };
  bool pad = prof == Bind::PAD;
  return {{pad ? "STICK / D-PAD" : n(In::L) + "  " + n(In::R), "MOVE"},
          {n(In::JUMP), "JUMP (DOWN + JUMP: DROP)"}, {n(In::LIGHT), "LIGHT ATTACK"},
          {n(In::HEAVY), "VOW STRIKE / PARRY"}, {n(In::DODGE), "DODGE / DASH / FEINT"},
          {n(In::GB), "GRAPPLE (DOWN: SWAP WEAPON)"}, {n(In::GUARD), "GUARD (HOLD) + UP / DOWN"}, {pad ? "DOWN" : n(In::D), "FAST FALL"},
          {pad ? n(In::START) : "ESC", "PAUSE"}};
}
const char* RULES[] = {
    "Damage heats your rival's iron. The hotter it is, the further they fly off the screen.",
    "Attacks come from high, middle or low. The gems above a fighter show which.",
    "Hold guard and match that direction to block: up for high, down for low.",
    "Parry: while guarding the right way, press heavy just before the hit lands.",
    "A grapple beats a guard. Press it yourself when grabbed to counter.",
    "Feint a vow strike with dodge, or turn it into a grapple.",
    "When a light attack lands, combo into a different attack, a jump or a dodge.",
    "In the air, heavy carries you up and down + heavy is a plunge.",
};
}  // namespace

void HelpScreen::update(App& app) {
  if (In::anyPressed(In::BACK) >= 0 || In::anyPressed(In::CONFIRM) >= 0) { Audio::back(); app.go(ScreenId::Mode); }
}
void HelpScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 1);
  float s = scaleOf(v), cx = v.x + v.w / 2;
  UI::title("HOW TO PLAY", cx, v.y + v.h * 0.09f, 58 * s, 4 * s);
  float cw = 470 * s, ch = 480 * s, top = v.y + v.h * 0.17f;
  struct Col2 { float x; const char* head; Rows rows; };
  Col2 cols[2] = {{cx - cw * 1.55f, "CONTROLLER", rowsFor(Bind::PAD)}, {cx - cw / 2, "KEYBOARD P1", rowsFor(Bind::KB1)}};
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
  UI::text("THE BASICS", rx + rw / 2, top + 34 * s, 24 * s, hex(0xf1c46a), CENTER, 0.15f);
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
    y += 29 * s;
  }
  UI::hint("PRESS B / ESC TO RETURN   -   REBIND KEYS IN MAIN MENU > CONTROLS", v);
}
