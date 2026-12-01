// A single match: fighters, stage, timing (hitstop / slow-mo / countdown) and drawing.
#pragma once
#include <vector>
#include "../render/camera.h"
#include "../render/effects.h"
#include "../render/stage_render.h"
#include "ai.h"
#include "fighter.h"
#include "stage.h"

struct PlayerCfg { int ch = 0; int device = -1; bool cpu = false; };
struct MatchCfg {
  PlayerCfg players[2];
  int stocks = 3, stage = 0, level = 1;
};

class Game {
 public:
  static constexpr int COUNT = 180;

  MatchCfg cfg;
  const StageDef* sd;
  Stage stage;
  std::vector<Fighter> fighters;
  std::vector<AI> ais;
  Effects fx;
  Camera cam;
  StageFx stageFx;
  int frame = 0, stop = 0, countdown = COUNT, fightT = 0, over = 0, slowmo = 0;
  Fighter* winner = nullptr;
  bool quiet = false;  // rollback re-simulation: no audio / effects / animation

  explicit Game(const MatchCfg& c);
  Game(const Game&) = delete;
  Game& operator=(const Game&) = delete;

  Fighter* opponentOf(const Fighter* f);
  void hitstop(int n) { if (n > stop) stop = n; }
  void event(Ev e, Fighter& f, const EvData& d);
  void update();                    // local play: gathers inputs itself
  void step(const Intent in[2]);    // one tick with given inputs (online play)
  void draw(const View& v);

 private:
  Intent intentFor(int i);
  void tickVisuals(bool full);
  void separate();
  void checkBlast();
  void ko(Fighter& f);
};
