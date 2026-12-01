// Online menu: host a game, or type an address and join one.
#include <GLFW/glfw3.h>
#include <cctype>
#include <cmath>
#include <fstream>
#include "../core/audio.h"
#include "../core/bindings.h"
#include "../core/input.h"
#include "screens.h"
#include "widgets.h"

namespace {
std::string addrFile() {
  std::string p = Bind::path();
  size_t cut = p.find_last_of("/\\");
  return (cut == std::string::npos ? std::string() : p.substr(0, cut + 1)) + "last_address.txt";
}
std::string loadAddr() {
  std::ifstream in(addrFile());
  std::string s;
  std::getline(in, s);
  return s;
}
void saveAddr(const std::string& a) {
  std::ofstream out(addrFile());
  out << a << '\n';
}
bool allowed(char c) { return std::isalnum((unsigned char)c) || c == '.' || c == ':' || c == '-'; }
}  // namespace

void OnlineScreen::enter(App& app) {
  sel = 0; t = 0; editing = false; msg.clear();
  if (app.joinAddr.empty()) app.joinAddr = loadAddr();
  app.closeNet();
}

void OnlineScreen::update(App& app) {
  t++;
  auto doJoin = [&]() {
    if (app.joinAddr.empty()) { msg = "TYPE THE HOST'S ADDRESS FIRST"; editing = true; return; }
    saveAddr(app.joinAddr);
    app.net = std::make_unique<Session>();
    app.net->join(app.joinAddr);
    Audio::confirm();
    app.go(ScreenId::Lobby);
  };
  if (editing) {
    for (char c : In::typedText()) if (allowed(c) && app.joinAddr.size() < 48) app.joinAddr += c;
    int key = In::capturedKey();
    if (key == GLFW_KEY_BACKSPACE && !app.joinAddr.empty()) app.joinAddr.pop_back();
    if (key == GLFW_KEY_ESCAPE) { editing = false; Audio::back(); }
    if (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) { editing = false; doJoin(); }
    return;
  }
  if (In::anyNav(In::U) >= 0) { sel = (sel + 2) % 3; Audio::ui(); }
  if (In::anyNav(In::D) >= 0) { sel = (sel + 1) % 3; Audio::ui(); }
  if (In::anyPressed(In::BACK) >= 0) { Audio::back(); app.go(ScreenId::Mode); return; }
  int id = In::anyPressed(In::CONFIRM);
  if (id < 0) return;
  app.owner = id;
  if (sel == 0) {
    app.net = std::make_unique<Session>();
    if (!app.net->host(Net::DEFAULT_PORT)) { msg = app.net->error; app.net.reset(); Audio::back(); return; }
    Audio::confirm();
    app.go(ScreenId::Lobby);
  } else if (sel == 1) {
    if (id >= 2 && !app.joinAddr.empty()) { doJoin(); return; }  // controller: join the remembered address
    editing = true; msg.clear(); Audio::ui();
  } else {
    Audio::back();
    app.go(ScreenId::Mode);
  }
}

void OnlineScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 1);
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("ONLINE", cx, v.y + v.h * 0.12f, 90 * s, 8 * s);
  float bw = 640 * s, bh = 84 * s, y0 = v.y + v.h * 0.27f;
  static const std::string me = Net::localIp() + ":" + std::to_string(Net::DEFAULT_PORT);
  UI::button("HOST GAME", cx - bw / 2, y0, bw, bh, sel == 0, "YOUR ADDRESS: " + me);
  std::string field = app.joinAddr;
  if (editing && (t / 20) % 2 == 0) field += "_";
  std::string sub = editing ? "ADDRESS: " + field + "   (ENTER TO CONNECT)"
                            : app.joinAddr.empty() ? "PRESS A / ENTER, THEN TYPE THE HOST'S ADDRESS"
                                                   : "ADDRESS: " + app.joinAddr + "   (A / ENTER TO EDIT)";
  UI::button("JOIN GAME", cx - bw / 2, y0 + bh + 18 * s, bw, bh, sel == 1 || editing, sub);
  UI::button("BACK", cx - bw / 2, y0 + 2 * (bh + 18 * s), bw, bh * 0.75f, sel == 2 && !editing);

  float py = y0 + 3 * (bh + 18 * s) + 10 * s, pw = 900 * s;
  UI::panel(cx - pw / 2, py, pw, 150 * s, withA(WHITE, 0.1f));
  const char* lines[4] = {
      "SAME NETWORK: JOIN WITH THE HOST'S ADDRESS SHOWN ABOVE.",
      "OVER THE INTERNET: THE HOST FORWARDS UDP PORT 47820 AND SHARES THEIR PUBLIC IP,",
      "OR BOTH PLAYERS JOIN THE SAME VPN (E.G. TAILSCALE / ZEROTIER) AND USE THAT ADDRESS.",
      "ROLLBACK NETCODE - BEST UNDER ~120 MS PING. CTRL+V PASTES AN ADDRESS.",
  };
  for (int i = 0; i < 4; i++) UI::text(lines[i], cx, py + 30 * s + i * 30 * s, 14 * s, withA(WHITE, 0.7f), CENTER, 0.12f);
  if (!msg.empty()) UI::text(msg, cx, py + 180 * s, 18 * s, hex(0xff8a7a), CENTER, 0.14f);
  UI::hint(editing ? "TYPE ADDRESS     ENTER CONNECT     ESC CANCEL" : "UP / DOWN SELECT     A / ENTER CHOOSE     B / ESC BACK", v);
}
