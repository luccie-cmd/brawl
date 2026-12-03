// A single match: fighters, weapon drops, stage, timing (hitstop / slow-mo / countdown) and drawing.
#pragma once
#include <vector>
#include "../render/camera.h"
#include "../render/effects.h"
#include "../render/stage_render.h"
#include "ai.h"
#include "fighter.h"
#include "items.h"
#include "stage.h"

struct PlayerCfg { int ch = 0; int device = -1; bool cpu = false; };
struct MatchCfg {
  PlayerCfg players[2];
  int stocks = 3, stage = 0, level = 1;
  uint32_t seed = 1;  // weapon drops; both online players must share it
};

// Match-wide simulation state; same rules as FighterState (plain 4-byte fields).
struct GameState {
  int32_t frame = 0, stop = 0, countdown = 180, fightT = 0, over = 0, slowmo = 0, winner = -1;
  int32_t dropT = 20, dropped = 0;
  uint32_t rng = 1;
  Item items[NITEMS];
};

class Game : public GameState {
 public:
  MatchCfg cfg;
  const StageDef* sd;
  Stage stage;
  std::vector<Fighter> fighters;
  std::vector<AI> ais;
  Effects fx;
  Camera cam;
  StageFx stageFx;
  bool quiet = false;  // rollback re-simulation: no audio / effects / animation

  explicit Game(const MatchCfg& c);
  Game(const Game&) = delete;
  Game& operator=(const Game&) = delete;

  Fighter* opponentOf(const Fighter* f) { return &fighters[1 - f->idx]; }
  Fighter* winnerF() { return winner < 0 ? nullptr : &fighters[winner]; }
  uint32_t random();  // deterministic, part of the match state
  void hitstop(int n) { if (n > stop) stop = n; }
  void event(Ev e, Fighter& f, const EvData& d);
  void update();                    // local play: gathers inputs itself
  void step(const Intent in[2]);    // one tick with given inputs (online play)
  void draw(const View& v);

 private:
  Intent intentFor(int i);
  void tickVisuals(bool full);
  void checkBlast();
  void ko(Fighter& f);
};
