// Connect by code: show this machine's code, type the friend's code, connect.
#include <GLFW/glfw3.h>
#include <cctype>
#include <cmath>
#include "../core/audio.h"
#include "../core/input.h"
#include "../gfx/font.h"
#include "../net/joincode.h"
#include "screens.h"
#include "widgets.h"

void CodeScreen::enter(App& app) {
  t = 0; copiedT = 0; msg.clear(); typed.clear();
  app.closeNet();
  app.net = std::make_unique<Session>();
  if (!app.net->prepare()) msg = app.net->error;
}

void CodeScreen::update(App& app) {
  t++;
  if (copiedT > 0) copiedT--;
  if (!app.net) { app.go(ScreenId::Online); return; }
  Session& s = *app.net;
  s.poll();
  bool ready = s.codeReady();

  for (char c : In::typedText())
    if ((std::isalnum((unsigned char)c) || c == '-') && typed.size() < 32) typed += (char)std::toupper((unsigned char)c);
  int key = In::capturedKey();
  if (key == GLFW_KEY_BACKSPACE && !typed.empty()) typed.pop_back();
  if (key == GLFW_KEY_C && In::ctrlHeld() && ready) { In::setClipboard(s.myCode); copiedT = 120; Audio::ui(); }
  if (key == GLFW_KEY_ESCAPE || In::anyPressed(In::BACK) >= 2) { Audio::back(); app.go(ScreenId::Online); return; }
  if ((key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) && ready) {
    if (s.connectCode(typed, app.relayAddr)) { Audio::confirm(); app.go(ScreenId::Lobby); }
    else { msg = s.error; Audio::back(); }
  }
}

void CodeScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 1);
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("CONNECT BY CODE", cx, v.y + v.h * 0.1f, 70 * s, 6 * s);
  Session* ses = app.net.get();
  bool ready = ses && ses->codeReady();

  float pw = 1000 * s, py = v.y + v.h * 0.2f;
  UI::panel(cx - pw / 2, py, pw, 190 * s, hex(0xf1c46a), 18 * s);
  UI::text("1.  SEND THIS CODE TO YOUR FRIEND", cx, py + 34 * s, 18 * s, withA(WHITE, 0.75f), CENTER, 0.14f);
  if (!ready) {
    float al = 0.5f + 0.5f * std::fabs(std::sin(t * 0.08f));
    UI::text("FINDING YOUR PUBLIC ADDRESS...", cx, py + 100 * s, 30 * s, withA(WHITE, al), CENTER, 0.15f);
  } else {
    TextStyle ts;
    ts.px = 44 * s; ts.col = hex(0xfff1c8); ts.weight = 0.15f; ts.spacing = 2 * s;
    ts.glow = hex(0xffb85a); ts.glowR = 10 * s;
    Txt::draw(ses->myCode, cx, py + 100 * s, ts);
    std::string note = copiedT > 0 ? "COPIED TO CLIPBOARD!" : "CTRL+C TO COPY";
    if (!ses->publicKnown()) note = "COULD NOT REACH THE INTERNET - THIS CODE ONLY WORKS ON YOUR OWN NETWORK";
    UI::text(note, cx, py + 158 * s, 15 * s, copiedT > 0 ? hex(0x7dffa0) : withA(WHITE, 0.6f), CENTER, 0.13f);
  }

  float fy = py + 220 * s;
  UI::panel(cx - pw / 2, fy, pw, 170 * s, withA(WHITE, 0.15f), 18 * s);
  UI::text("2.  TYPE OR PASTE (CTRL+V) YOUR FRIEND'S CODE", cx, fy + 34 * s, 18 * s, withA(WHITE, 0.75f), CENTER, 0.14f);
  std::string shown = typed.empty() ? "XXXX-XXXX-XXXX-XXXX-XXXXX" : typed;
  if ((t / 20) % 2 == 0) shown += "_";
  UI::text(shown, cx, fy + 96 * s, 44 * s, typed.empty() ? withA(WHITE, 0.25f) : WHITE, CENTER, 0.15f);
  UI::text("3.  BOTH PRESS ENTER (WITHIN ~20 SECONDS OF EACH OTHER)", cx, fy + 146 * s, 15 * s, withA(WHITE, 0.6f), CENTER, 0.13f);

  std::string relay = app.relayAddr.empty() ? "RELAY: NONE (DIRECT CONNECTION ONLY)" : "RELAY FALLBACK: " + app.relayAddr;
  UI::text(relay, cx, fy + 210 * s, 15 * s, withA(WHITE, 0.5f), CENTER, 0.13f);
  if (!msg.empty()) UI::text(msg, cx, fy + 250 * s, 20 * s, hex(0xff8a7a), CENTER, 0.14f);
  UI::hint("ENTER CONNECT     CTRL+C COPY YOUR CODE     CTRL+V PASTE     ESC BACK", v);
}
