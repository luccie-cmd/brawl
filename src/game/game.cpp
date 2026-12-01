#include "game.h"
#include <algorithm>
#include <cmath>
#include "../core/audio.h"
#include "../core/input.h"
#include "../gfx/draw.h"
#include "../render/fighter_render.h"
#include "../render/hud.h"
#include "../render/indicator.h"
#include "combat.h"

Game::Game(const MatchCfg& c) : cfg(c), sd(&STAGES[c.stage]), stage(makeStage(*sd)) {
  static const Col TEAM[2] = {hex(0xff4d5e), hex(0x3fa9ff)};
  fighters.reserve(2);
  for (int i = 0; i < 2; i++) {
    const PlayerCfg& p = cfg.players[i];
    std::string tag = p.cpu ? "CPU" : "P" + std::to_string(i + 1);
    fighters.emplace_back(&CHARS[p.ch], i, sd->spawn[i][0], sd->spawn[i][1], TEAM[i], tag, cfg.stocks);
    Fighter& f = fighters.back();
    f.cpu = p.cpu; f.device = p.device; f.game = this;
    ais.emplace_back(cfg.level);
  }
  stageFx = SR::create(*sd);
  for (Fighter& f : fighters) FR::tick(f);
}

Fighter* Game::opponentOf(const Fighter* f) {
  for (Fighter& o : fighters) if (&o != f) return &o;
  return nullptr;
}

Intent Game::intentFor(int i) {
  if (countdown > 0 || over) return Intent();
  Fighter& f = fighters[i];
  if (f.cpu) return ais[i].think(f, opponentOf(&f));
  return In::intent(f.device);
}

void Game::update() {
  Intent in[2] = {intentFor(0), intentFor(1)};
  step(in);
}

// One deterministic simulation tick with externally supplied inputs (used directly
// by online play). With `quiet` set (rollback re-simulation) no sound, particles or
// animation are produced — only gameplay state advances.
void Game::step(const Intent in[2]) {
  frame++;
  for (int i = 0; i < (int)fighters.size(); i++) fighters[i].feed(countdown > 0 || over ? Intent() : in[i]);
  if (countdown > 0) {
    if (countdown % 60 == 0 && !quiet) Audio::count(false);
    countdown--;
    if (countdown == 0) { if (!quiet) Audio::count(true); fightT = 50; }
  }
  if (fightT > 0) fightT--;
  if (over) over++;

  if (stop > 0) { stop--; tickVisuals(false); return; }
  if (slowmo > 0) {
    slowmo--;
    if (slowmo % 3 != 0) { tickVisuals(false); return; }
  }
  for (Fighter& f : fighters) f.update(*this);
  Combat::check(*this);
  separate();
  checkBlast();
  tickVisuals(true);
}

void Game::tickVisuals(bool full) {
  if (quiet) return;
  if (full) for (Fighter& f : fighters) FR::tick(f);
  for (Fighter& f : fighters) {  // smoke trail behind launched fighters
    float sp = std::hypot(f.vx, f.vy);
    if (full && f.state == St::Hitstun && f.stunKb >= Combat::LAUNCH_KB && sp > 6)
      fx.launchTrail(f.x, f.y - f.h() * 0.5f, f.vx, f.vy, f.team);
  }
  fx.update();
  SR::update(stageFx, cam);
  cam.update(fighters, fx.shake);
}

void Game::separate() {
  Fighter& a = fighters[0];
  Fighter& b = fighters[1];
  if (!a.alive() || !b.alive()) return;
  auto skip = [](const Fighter& f) { return f.state == St::Grabbed || f.state == St::Dodge; };
  if (skip(a) || skip(b)) return;
  float dx = b.x - a.x;
  if (std::fabs(dx) < 36 && std::fabs(b.y - a.y) < 60) {
    float s = dx != 0 ? signf(dx) : 1.f, push = (36 - std::fabs(dx)) * 0.25f;
    a.x -= s * push; b.x += s * push;
  }
}

void Game::checkBlast() {
  for (Fighter& f : fighters) {
    if (!f.alive()) continue;
    if (f.x < stage.bl || f.x > stage.br || f.y < stage.bt || f.y > stage.bb) ko(f);
  }
}

void Game::ko(Fighter& f) {
  f.stocks--;
  Fighter* opp = opponentOf(&f);
  if (opp) opp->stats.kos++;
  event(Ev::KO, f, EvData());
  f.setState(St::Dead);
  f.vx = f.vy = 0; f.hasAtk = false; f.grabTarget = nullptr;
  if (f.stocks <= 0 && !over) { over = 1; winner = opp; slowmo = 60; }
}

void Game::draw(const View& v) {
  cam.W = v.w; cam.H = v.h;
  SR::drawBack(stageFx, cam, v, frame);
  cam.apply(v);
  SR::drawPlatforms(stageFx, stage, frame);
  std::vector<Fighter*> live;
  for (Fighter& f : fighters) if (f.alive()) live.push_back(&f);
  for (Fighter* f : live) Indicator::drawShadow(*f, stage);
  std::stable_sort(live.begin(), live.end(), [](Fighter* a, Fighter* b) {
    return (a->state == St::Attack) < (b->state == St::Attack);
  });
  for (Fighter* f : live) FR::draw(*f);
  fx.draw();
  for (Fighter* f : live) Indicator::draw(*f, frame);
  SR::drawFront(stageFx, cam, v, frame);
  D::resetTransform();
  SR::drawGrade(stageFx, v);
  fx.drawScreen(v);
  HUD::draw(*this, v);
}
