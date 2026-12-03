// Concrete screen classes.
#pragma once
#include <string>
#include <vector>
#include "app.h"

struct TitleScreen : Screen {
  int t = 0;
  void enter(App&) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};

struct ModeScreen : Screen {
  struct Item { std::string label, sub; };
  int sel = 0;
  std::vector<Item> items(App& app);
  void enter(App&) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};

struct HelpScreen : Screen {
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};

struct ControlsScreen : Screen {
  int tab = 0, sel = 0, capT = 0, msgT = 0;
  bool capturing = false;
  std::string msg;
  void enter(App&) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;

 private:
  void finishCapture(int code);
};

struct SelectScreen : Screen {
  struct Slot { int device = -1, cursor = 0; bool locked = false, cpu = false; };
  Slot slots[2];
  bool hasPrev = false;
  std::vector<Fighter> cards, big;
  int t = 0;
  void enter(App& app) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;

 private:
  void setCursor(int i, int c);
  bool controlSlot(int i, int dev);
  void commit(App& app);
  void drawCard(int i, float x, float y, float w, float h, float s);
  void drawSlot(int i, const View& v, float s);
};

struct StageScreen : Screen {
  int sel = 0, t = 0;
  Backdrop thumbs[NSTAGES];
  void enter(App& app) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};

struct FightScreen : Screen {
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};

struct PauseScreen : Screen {
  int sel = 0;
  void enter(App&) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};

struct ResultsScreen : Screen {
  int sel = 0, t = 0;
  std::vector<Fighter> hero;
  void enter(App& app) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};

struct OnlineScreen : Screen {
  int sel = 0, t = 0;
  bool editing = false;
  std::string msg, code;
  void enter(App& app) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};

struct LobbyScreen : Screen {
  int t = 0, copiedT = 0;
  bool onMap = false;  // host: left / right picks the map instead of the champion
  Backdrop maps[NSTAGES];
  std::vector<Fighter> mine, theirs;
  void enter(App& app) override;
  void update(App& app) override;
  void draw(App& app, const View& v) override;

 private:
  void launch(App& app);
  void drawMaps(const Session& s, int stage, const View& v, float y, float sc);
};

struct NetFightScreen : Screen {
  int leaveT = 0;
  void enter(App&) override { leaveT = 0; }
  void update(App& app) override;
  void draw(App& app, const View& v) override;
};
