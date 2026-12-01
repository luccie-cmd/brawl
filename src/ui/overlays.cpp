// In-match screens: fight (live game), pause menu, results, plus screen routing.
#include <cmath>
#include "../core/audio.h"
#include "../core/input.h"
#include "../render/fighter_render.h"
#include "screens.h"
#include "widgets.h"

void App::go(ScreenId s) {
  id = s;
  screen = screenFor(s);
  screen->enter(*this);
}

void App::startMatch() {
  game = std::make_unique<Game>(cfg);
  go(ScreenId::Fight);
}

Screen* screenFor(ScreenId id) {
  static TitleScreen title;
  static ModeScreen mode;
  static HelpScreen help;
  static ControlsScreen controls;
  static SelectScreen select;
  static StageScreen stage;
  static FightScreen fight;
  static PauseScreen pause;
  static ResultsScreen results;
  static OnlineScreen online;
  static CodeScreen code;
  static LobbyScreen lobby;
  static NetFightScreen netFight;
  switch (id) {
    case ScreenId::Title: return &title;
    case ScreenId::Mode: return &mode;
    case ScreenId::Help: return &help;
    case ScreenId::Controls: return &controls;
    case ScreenId::Select: return &select;
    case ScreenId::StageSel: return &stage;
    case ScreenId::Fight: return &fight;
    case ScreenId::Pause: return &pause;
    case ScreenId::Results: return &results;
    case ScreenId::Online: return &online;
    case ScreenId::Code: return &code;
    case ScreenId::Lobby: return &lobby;
    case ScreenId::NetFight: return &netFight;
  }
  return &title;
}

void FightScreen::update(App& app) {
  Game& g = *app.game;
  for (Fighter& f : g.fighters) {
    if (f.device >= 0 && In::pressed(f.device, In::START) && !g.over) {
      app.pauseBy = f.device; Audio::ui(); app.go(ScreenId::Pause);
      return;
    }
  }
  if (g.fighters[0].cpu && g.fighters[1].cpu && In::anyPressed(In::START) >= 0) {  // demo mode
    app.go(ScreenId::Mode);
    return;
  }
  g.update();
  if (g.over > 170) app.go(ScreenId::Results);
}
void FightScreen::draw(App& app, const View& v) { app.game->draw(v); }

void PauseScreen::enter(App&) { sel = 0; }
void PauseScreen::update(App& app) {
  int d = app.pauseBy;
  if (In::nav(d, In::U)) { sel = (sel + 2) % 3; Audio::ui(); }
  if (In::nav(d, In::D)) { sel = (sel + 1) % 3; Audio::ui(); }
  if (In::pressed(d, In::START) || In::pressed(d, In::BACK)) { Audio::back(); app.go(ScreenId::Fight); return; }
  if (In::pressed(d, In::CONFIRM)) {
    Audio::confirm();
    if (sel == 0) app.go(ScreenId::Fight);
    else if (sel == 1) app.startMatch();
    else app.go(ScreenId::Mode);
  }
}
void PauseScreen::draw(App& app, const View& v) {
  app.game->draw(v);
  D::resetTransform();
  D::rect(v.x, v.y, v.w, v.h, rgb255(5, 3, 8, 0.6f));
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("PAUSED", cx, v.y + v.h * 0.28f, 90 * s, 8 * s);
  const char* items[3] = {"RESUME", "RESTART", "QUIT TO MENU"};
  float bw = 420 * s, bh = 70 * s;
  for (int i = 0; i < 3; i++) UI::button(items[i], cx - bw / 2, v.y + v.h * 0.4f + i * (bh + 16 * s), bw, bh, i == sel);
}

void ResultsScreen::enter(App& app) {
  sel = 0; t = 0;
  hero.clear();
  Fighter* w = app.game->winner;
  if (w) {
    hero.emplace_back(w->def, w->idx, 0.f, 0.f, w->team, w->tag, 3);
    Fighter& h = hero.back();
    h.onGround = true; h.guard = true; h.stance = HIGH; h.facing = 1;
  }
}
void ResultsScreen::update(App& app) {
  t++;
  for (Fighter& h : hero) { h.anim.t++; FR::tick(h); }
  bool online = app.net && app.netMatch;
  int n = online ? 2 : 3;
  if (online) {
    // Keep exchanging (idle) inputs so the rival's simulation never starves.
    app.net->poll();
    if (app.net->state == NetState::Connected) app.netMatch->tick(Intent());
  }
  if (In::anyNav(In::U) >= 0) { sel = (sel + n - 1) % n; Audio::ui(); }
  if (In::anyNav(In::D) >= 0) { sel = (sel + 1) % n; Audio::ui(); }
  if (In::anyPressed(In::CONFIRM) >= 0 && t > 30) {
    Audio::confirm();
    if (online) {
      bool lost = app.net->state != NetState::Connected;
      if (sel == 0 && !lost) { app.net->match = nullptr; app.netMatch.reset(); app.go(ScreenId::Lobby); }
      else app.go(ScreenId::Online);
      return;
    }
    if (sel == 0) app.startMatch();
    else if (sel == 1) app.go(ScreenId::Select);
    else app.go(ScreenId::Mode);
  }
}
void ResultsScreen::draw(App& app, const View& v) {
  Game& g = *app.game;
  g.draw(v);
  D::resetTransform();
  D::rectH(v.x, v.y, v.w, v.h, rgb255(5, 3, 8, 0.92f), rgb255(5, 3, 8, 0.7f));
  float s = std::fmin(v.w / 1600.f, v.h / 900.f);
  Fighter* w = g.winner;
  if (!hero.empty() && w) {
    D::save(); D::additive(true);
    D::radial(v.x + v.w * 0.25f, v.y + v.h * 0.6f, 380 * s, withA(w->team, 0.35f), withA(w->team, 0));
    D::restore();
    FR::preview(hero[0], v.x + v.w * 0.25f, v.y + v.h * 0.82f, 3.4f * s);
  }
  float tx = v.x + v.w * 0.66f, tw = 600 * s, ty = v.y + v.h * 0.31f;
  UI::title("VICTORY", tx, v.y + v.h * 0.14f, 96 * s, 8 * s);
  if (w) UI::text(std::string(w->def->name) + "  -  " + w->tag, tx, v.y + v.h * 0.24f, 32 * s, w->team, CENTER, 0.15f);
  UI::panel(tx - tw / 2, ty, tw, 280 * s, withA(WHITE, 0.1f));
  for (size_t i = 0; i < g.fighters.size(); i++) {
    const Fighter& f = g.fighters[i];
    UI::text(f.tag + " " + f.def->name, tx + (i ? 1 : -1) * tw * 0.25f, ty + 34 * s, 18 * s, f.team, CENTER, 0.15f);
  }
  const char* rows[5] = {"KOS", "DAMAGE DEALT", "PARRIES", "BLOCKS", "GUARD BREAKS"};
  for (int r = 0; r < 5; r++) {
    float y = ty + 76 * s + r * 40 * s;
    UI::text(rows[r], tx, y, 14 * s, withA(WHITE, 0.55f), CENTER, 0.13f);
    for (size_t i = 0; i < g.fighters.size(); i++) {
      const Stats& st = g.fighters[i].stats;
      int val = r == 0 ? st.kos : r == 1 ? (int)std::lround(st.dealt) : r == 2 ? st.parries : r == 3 ? st.blocks : st.gbs;
      UI::text(std::to_string(val), tx + (i ? 1 : -1) * tw * 0.25f, y, 22 * s, WHITE, CENTER, 0.15f);
    }
  }
  bool online = app.net && app.netMatch;
  bool lost = online && app.net->state != NetState::Connected;
  const char* items[3] = {"REMATCH", "CHARACTER SELECT", "MAIN MENU"};
  const char* netItems[2] = {lost ? "OPPONENT LEFT" : "BACK TO LOBBY", "LEAVE"};
  float bw = 380 * s, bh = 60 * s;
  if (online) {
    for (int i = 0; i < 2; i++) UI::button(netItems[i], tx - bw / 2, v.y + v.h * 0.67f + i * (bh + 14 * s), bw, bh, i == sel);
    return;
  }
  for (int i = 0; i < 3; i++) UI::button(items[i], tx - bw / 2, v.y + v.h * 0.67f + i * (bh + 14 * s), bw, bh, i == sel);
}
