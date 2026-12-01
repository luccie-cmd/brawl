// Online match screen: drives the rollback NetMatch and shows connection overlays.
#include <cmath>
#include "../core/audio.h"
#include "../core/input.h"
#include "screens.h"
#include "widgets.h"

void App::closeNet() {
  if (net) net->leave();
  net.reset();
  netMatch.reset();
}

void NetFightScreen::update(App& app) {
  if (!app.net || !app.netMatch || !app.game) { app.go(ScreenId::Online); return; }
  Session& s = *app.net;
  s.poll();
  if (s.state == NetState::Failed) {
    if (In::anyPressed(In::CONFIRM) >= 0 || In::anyPressed(In::BACK) >= 0) { Audio::back(); app.go(ScreenId::Online); }
    return;
  }
  // Start / Esc twice leaves the match (the game cannot be paused online).
  if (leaveT > 0) leaveT--;
  if (In::anyPressed(In::START) >= 0) {
    if (leaveT > 0) { Audio::back(); app.go(ScreenId::Online); return; }
    leaveT = 120;
  }
  app.netMatch->tick(In::intent(app.owner));
  if (app.game->over > 170) app.go(ScreenId::Results);
}

void NetFightScreen::draw(App& app, const View& v) {
  if (!app.game) return;
  app.game->draw(v);
  D::resetTransform();
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  Session* ses = app.net.get();
  if (ses) {
    int p = ses->pingMs;
    Col pc = p < 80 ? hex(0x7dffa0) : p < 150 ? hex(0xffd76a) : hex(0xff6a6a);
    UI::text("PING " + std::to_string(p) + " MS", v.x + v.w - 24 * s, v.y + 26 * s, 15 * s, pc, RIGHT, 0.14f);
    if (app.netMatch && app.netMatch->stallTicks > 20 && ses->state == NetState::Connected) {
      float al = 0.6f + 0.4f * std::fabs(std::sin(app.frame * 0.1f));
      UI::text("WAITING FOR OPPONENT...", cx, v.y + v.h * 0.2f, 26 * s, withA(WHITE, al), CENTER, 0.15f);
    }
    if (ses->state == NetState::Failed) {
      D::rect(v.x, v.y, v.w, v.h, rgb255(5, 3, 8, 0.7f));
      UI::title("DISCONNECTED", cx, v.y + v.h * 0.4f, 70 * s, 6 * s);
      UI::text(ses->error, cx, v.y + v.h * 0.5f, 22 * s, hex(0xff8a7a), CENTER, 0.14f);
      UI::hint("A / ENTER TO RETURN", v);
      return;
    }
  }
  if (leaveT > 0) UI::text("PRESS START / ESC AGAIN TO LEAVE THE MATCH", cx, v.y + v.h * 0.12f, 20 * s, hex(0xffd76a), CENTER, 0.14f);
}
