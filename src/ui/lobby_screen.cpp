// Online lobby: connection status, both players pick champions, host picks the
// stage, both ready up -> the host starts the match on both machines.
#include "../core/keys.h"
#include <cmath>
#include "../core/audio.h"
#include "../core/input.h"
#include "../render/fighter_render.h"
#include "screens.h"
#include "widgets.h"

namespace {
const Col MINE = hex(0x7dffa0), THEIRS = hex(0xffa060);

void preview(std::vector<Fighter>& v, int ch, int facing, Col team) {
  if (!v.empty() && v[0].def == &CHARS[ch]) return;
  v.clear();
  v.emplace_back(&CHARS[ch], 0, 0.f, 0.f, team, "", 3);
  v[0].onGround = 1; v[0].facing = facing; v[0].weapon = CHARS[ch].weapons[0];
  FR::tick(v[0]);
}
}  // namespace

void LobbyScreen::enter(App& app) {
  t = 0; onMap = false;
  if (app.net) {
    app.net->mine.ready = 0;
    app.net->mine.stocks = (uint8_t)app.cfg.stocks;
    app.net->mine.stage = (uint8_t)app.cfg.stage;
  }
  mine.clear(); theirs.clear();
}

void LobbyScreen::launch(App& app) {
  Session& s = *app.net;
  int side = s.isHost ? 0 : 1;
  app.game = std::make_unique<Game>(s.startCfg);
  app.game->fighters[side].tag = "YOU";
  app.game->fighters[1 - side].tag = "RIVAL";
  app.netMatch = std::make_unique<NetMatch>(s, *app.game, side);
  s.match = app.netMatch.get();
  s.startPending = false;
  s.mine.ready = 0;
  app.go(ScreenId::NetFight);
}

void LobbyScreen::update(App& app) {
  t++;
  if (!app.net) { app.go(ScreenId::Online); return; }
  Session& s = *app.net;
  s.poll();
  if (copiedT > 0) copiedT--;
  if (s.state != NetState::Connected) {
    if (!s.roomCode.empty() && In::capturedKey() == GLFW_KEY_C && In::ctrlHeld()) { In::setClipboard(s.roomCode); copiedT = 120; Audio::ui(); }
    if (In::anyPressed(In::BACK) >= 0 || (s.state == NetState::Failed && In::anyPressed(In::CONFIRM) >= 0)) {
      Audio::back();
      app.go(ScreenId::Online);  // Online::enter closes the session
    }
    return;
  }
  if (s.startPending) { Audio::confirm(); launch(app); return; }

  for (Fighter* f : {mine.empty() ? nullptr : &mine[0], theirs.empty() ? nullptr : &theirs[0]})
    if (f) { f->anim.t++; FR::tick(*f); }

  if (!s.mine.ready) {
    if (s.isHost && !s.randomMap() && (In::anyNav(In::U) >= 0 || In::anyNav(In::D) >= 0)) { onMap = !onMap; Audio::ui(); }
    int dx = (In::anyNav(In::R) >= 0 ? 1 : 0) - (In::anyNav(In::L) >= 0 ? 1 : 0);
    if (dx && s.isHost && onMap) {
      s.mine.stage = (uint8_t)((s.mine.stage + dx + NSTAGES) % NSTAGES);
      app.cfg.stage = s.mine.stage;
      Audio::ui();
    } else if (dx) {
      s.mine.ch = (uint8_t)((s.mine.ch + dx + NCHARS) % NCHARS);
      Audio::ui();
    }
    if (In::anyPressed(In::CONFIRM) >= 0) { s.mine.ready = 1; Audio::confirm(); }
    else if (In::anyPressed(In::BACK) >= 0) { Audio::back(); app.go(ScreenId::Online); }
  } else if (In::anyPressed(In::BACK) >= 0) {
    s.mine.ready = 0; Audio::back();
  }
}

// Row of live previews; the host's pick is highlighted for both players.
void LobbyScreen::drawMaps(const Session& s, int stage, const View& v, float y, float sc) {
  float w = 196 * sc, h = 104 * sc, gap = 16 * sc, x0 = v.x + v.w / 2 - (NSTAGES * w + (NSTAGES - 1) * gap) / 2;
  bool active = s.isHost && onMap && !s.mine.ready;
  for (int i = 0; i < NSTAGES; i++) {
    float x = x0 + i * (w + gap);
    bool on = i == stage;
    D::scissor(x, y, w, h);
    UI::stageScene(maps[i], STAGES[i], View{x, y, w, h}, 0, -150, 0.5f, t);
    D::resetTransform();
    if (!on) D::rect(x, y, w, h, withA(BLACK, stage < 0 ? 0.25f : 0.55f));
    D::noScissor();
    D::roundRectStroke(x, y, w, h, 8 * sc, on ? 4 * sc : 1.5f, !on ? withA(WHITE, 0.15f) : active ? hex(0xffe2a8) : hex(0xb8843c));
    UI::text(STAGES[i].name, x + w / 2, y + h + 16 * sc, 13 * sc, on ? hex(0xffe2a8) : withA(WHITE, 0.5f), CENTER, 0.14f);
  }
  if (active) {
    UI::text("<", x0 - 24 * sc, y + h / 2, 34 * sc, WHITE, CENTER, 0.16f);
    UI::text(">", x0 + NSTAGES * (w + gap) - gap + 24 * sc, y + h / 2, 34 * sc, WHITE, CENTER, 0.16f);
  }
}

void LobbyScreen::draw(App& app, const View& v) {
  Session* s = app.net.get();
  int stage = s ? (s->isHost ? s->mine.stage : s->theirs.stage) % NSTAGES : 0;
  UI::backdrop(app, v, stage);
  float sc = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("ONLINE LOBBY", cx, v.y + v.h * 0.09f, 64 * sc, 6 * sc);
  if (!s) return;

  if (s->state != NetState::Connected) {
    bool failed = s->state == NetState::Failed, room = s->state == NetState::Finding && !s->roomCode.empty();
    std::string a = failed ? "CONNECTION FAILED" : s->status(), b;
    Col c = failed ? hex(0xff8a7a) : WHITE;
    if (failed) b = s->error;
    else if (room) b = copiedT > 0 ? "COPIED!" : "CTRL+C TO COPY THE CODE";
    else if (!s->online() && s->isHost) {
      static const std::string me = Net::localIp() + ":" + std::to_string(Net::DEFAULT_PORT);
      b = "SHARE YOUR ADDRESS: " + me;
    }
    if (room) {
      UI::text("ROOM CODE", cx, v.y + v.h * 0.22f, 20 * sc, withA(WHITE, 0.7f), CENTER, 0.14f);
      UI::title(s->roomCode, cx, v.y + v.h * 0.3f, 110 * sc, 16 * sc);
    }
    float al = 0.6f + 0.4f * std::fabs(std::sin(t * 0.06f));
    UI::text(a, cx, v.y + v.h * 0.42f, 34 * sc, withA(c, s->state == NetState::Failed ? 1.f : al), CENTER, 0.15f);
    UI::text(b, cx, v.y + v.h * 0.5f, 18 * sc, withA(WHITE, 0.75f), CENTER, 0.13f);
    UI::hint(s->state == NetState::Failed ? "A / ENTER OR B / ESC TO RETURN" : "B / ESC TO CANCEL", v);
    return;
  }

  preview(mine, s->mine.ch, 1, MINE);
  preview(theirs, s->theirs.ch, -1, THEIRS);
  float pw = 560 * sc, ph = 420 * sc, py = v.y + v.h * 0.15f;
  struct Side { const char* who; const LobbyInfo* info; std::vector<Fighter>* f; float x; Col c; };
  Side sides[2] = {{"YOU", &s->mine, &mine, cx - pw - 40 * sc, MINE}, {"RIVAL", &s->theirs, &theirs, cx + 40 * sc, THEIRS}};
  for (auto& sd : sides) {
    UI::panel(sd.x, py, pw, ph, sd.info->ready ? sd.c : withA(WHITE, 0.1f), 18 * sc);
    const CharDef& def = CHARS[sd.info->ch];
    D::radial(sd.x + pw / 2, py + ph * 0.45f, pw * 0.45f, withA(hex(def.cloth), 0.5f), withA(hex(def.cloth), 0));
    D::scissor(sd.x, py, pw, ph);
    FR::preview((*sd.f)[0], sd.x + pw / 2, py + ph * 0.7f, 2.0f * sc);
    D::noScissor();
    UI::text(sd.who, sd.x + 26 * sc, py + 34 * sc, 20 * sc, sd.c, LEFT, 0.16f);
    UI::text(def.name, sd.x + pw / 2, py + ph * 0.8f, 40 * sc, WHITE, CENTER, 0.15f);
    UI::text(def.title, sd.x + pw / 2, py + ph * 0.87f, 16 * sc, hex(def.trim), CENTER, 0.13f);
    UI::text(sd.info->ready ? "READY" : "CHOOSING...", sd.x + pw / 2, py + ph * 0.95f, 22 * sc,
             sd.info->ready ? sd.c : withA(WHITE, 0.6f), CENTER, 0.15f);
  }
  if (!s->mine.ready && !onMap) {
    UI::text("<", sides[0].x + 30 * sc, py + ph * 0.5f, 40 * sc, withA(WHITE, 0.7f), CENTER, 0.16f);
    UI::text(">", sides[0].x + pw - 30 * sc, py + ph * 0.5f, 40 * sc, withA(WHITE, 0.7f), CENTER, 0.16f);
  }
  float iy = py + ph + 26 * sc;
  UI::text(s->randomMap() ? "RANDOM MAP" : s->isHost ? "CHOOSE THE MAP" : "MAP - CHOSEN BY THE HOST", cx, iy, 18 * sc, hex(0xf1c46a), CENTER, 0.15f);
  drawMaps(*s, s->randomMap() ? -1 : stage, v, iy + 20 * sc, sc);
  std::string stocks = "LIVES: " + std::to_string(s->isHost ? s->mine.stocks : s->theirs.stocks);
  UI::text(stocks + "   -   " + s->status() + "   -   PING " + std::to_string(s->pingMs) + " MS", cx, iy + 170 * sc,
           15 * sc, withA(WHITE, 0.6f), CENTER, 0.13f);
  UI::hint(s->mine.ready ? "WAITING FOR RIVAL...     B / ESC UNREADY"
           : s->isHost && !s->randomMap() ? "UP / DOWN CHAMPION OR MAP     < > CHANGE     A / ENTER READY     B / ESC LEAVE"
                         : "< > CHAMPION     A / ENTER READY     B / ESC LEAVE", v);
}
