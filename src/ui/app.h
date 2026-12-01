// Application shell: screen routing, menu config and the live match.
#pragma once
#include <memory>
#include <string>
#include "../game/game.h"
#include "../net/netmatch.h"
#include "../net/session.h"

enum class ScreenId { Title, Mode, Help, Controls, Select, StageSel, Fight, Pause, Results, Online, Code, Lobby, NetFight };

struct App;
struct Screen {
  virtual ~Screen() = default;
  virtual void enter(App&) {}
  virtual void update(App& app) = 0;
  virtual void draw(App& app, const View& v) = 0;
};

// Animated stage backdrop used behind menus.
struct Backdrop {
  bool ready = false;
  StageFx st;
  Camera cam;
  Stage stage;
};

struct App {
  Screen* screen = nullptr;
  ScreenId id = ScreenId::Title;
  int frame = 0;
  int owner = 0;     // device that opened the menus
  int pauseBy = 0;
  bool quit = false;
  int mode = 0;      // 0 = vs CPU, 1 = local versus
  MatchCfg cfg;
  std::unique_ptr<Game> game;
  Backdrop bg[NSTAGES];
  std::unique_ptr<Session> net;         // online session (null when offline)
  std::unique_ptr<NetMatch> netMatch;   // active online match
  std::string joinAddr;                 // last address typed on the Online screen
  std::string relayAddr;                // optional relay server ("" = none)

  void go(ScreenId s);
  void startMatch();
  void closeNet();  // leave any online session and drop its match
};

Screen* screenFor(ScreenId id);
