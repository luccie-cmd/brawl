// Online menu: connect by code (any network), host / join by address (LAN or port
// forwarding), and an optional relay server for very strict networks.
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
enum Row { CODE, HOST, JOIN, RELAY, BACK, NROWS };

std::string cfgFile() {
  std::string p = Bind::path();
  size_t cut = p.find_last_of("/\\");
  return (cut == std::string::npos ? std::string() : p.substr(0, cut + 1)) + "online.cfg";
}
void loadCfg(App& app) {
  std::ifstream in(cfgFile());
  std::getline(in, app.joinAddr);
  std::getline(in, app.relayAddr);
}
void saveCfg(const App& app) {
  std::ofstream out(cfgFile());
  out << app.joinAddr << '\n' << app.relayAddr << '\n';
}
bool allowed(char c) { return std::isalnum((unsigned char)c) || c == '.' || c == ':' || c == '-'; }
}  // namespace

void OnlineScreen::enter(App& app) {
  sel = 0; t = 0; editing = false; msg.clear();
  static bool loaded = false;
  if (!loaded) { loadCfg(app); loaded = true; }
  app.closeNet();
}

void OnlineScreen::update(App& app) {
  t++;
  std::string& field = sel == RELAY ? app.relayAddr : app.joinAddr;
  auto doJoin = [&]() {
    if (app.joinAddr.empty()) { msg = "TYPE THE HOST'S ADDRESS FIRST"; editing = true; return; }
    saveCfg(app);
    app.net = std::make_unique<Session>();
    app.net->join(app.joinAddr);
    Audio::confirm();
    app.go(ScreenId::Lobby);
  };
  if (editing) {
    for (char c : In::typedText()) if (allowed(c) && field.size() < 48) field += c;
    int key = In::capturedKey();
    if (key == GLFW_KEY_BACKSPACE && !field.empty()) field.pop_back();
    if (key == GLFW_KEY_ESCAPE || ((key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) && sel == RELAY)) {
      editing = false; saveCfg(app); Audio::ui();
    } else if ((key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) && sel == JOIN) {
      editing = false; doJoin();
    }
    return;
  }
  if (In::anyNav(In::U) >= 0) { sel = (sel + NROWS - 1) % NROWS; Audio::ui(); }
  if (In::anyNav(In::D) >= 0) { sel = (sel + 1) % NROWS; Audio::ui(); }
  if (In::anyPressed(In::BACK) >= 0) { Audio::back(); app.go(ScreenId::Mode); return; }
  int id = In::anyPressed(In::CONFIRM);
  if (id < 0) return;
  app.owner = id;
  msg.clear();
  switch (sel) {
    case CODE: Audio::confirm(); app.go(ScreenId::Code); break;
    case HOST:
      app.net = std::make_unique<Session>();
      if (!app.net->host(Net::DEFAULT_PORT)) { msg = app.net->error; app.net.reset(); Audio::back(); return; }
      Audio::confirm();
      app.go(ScreenId::Lobby);
      break;
    case JOIN:
      if (id >= 2 && !app.joinAddr.empty()) { doJoin(); return; }  // controller: use remembered address
      editing = true; Audio::ui();
      break;
    case RELAY: editing = true; Audio::ui(); break;
    default: Audio::back(); app.go(ScreenId::Mode); break;
  }
}

void OnlineScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 1);
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("ONLINE", cx, v.y + v.h * 0.1f, 84 * s, 8 * s);
  static const std::string me = Net::localIp() + ":" + std::to_string(Net::DEFAULT_PORT);
  auto fieldText = [&](const std::string& val, bool edit, const char* empty) {
    std::string f = val + (edit && (t / 20) % 2 == 0 ? "_" : "");
    return edit ? f + "   (ENTER TO CONFIRM)" : val.empty() ? std::string(empty) : val;
  };
  struct Item { const char* label; std::string sub; };
  Item items[NROWS] = {
      {"CONNECT BY CODE", "RECOMMENDED - WORKS ACROSS DIFFERENT WIFI / NETWORKS"},
      {"HOST ON THIS NETWORK", "LAN ADDRESS: " + me},
      {"JOIN BY ADDRESS", "ADDRESS: " + fieldText(app.joinAddr, editing && sel == JOIN, "PRESS A / ENTER TO TYPE")},
      {"RELAY SERVER (OPTIONAL)", fieldText(app.relayAddr, editing && sel == RELAY, "NONE - USED BY CONNECT BY CODE ON STRICT NETWORKS")},
      {"BACK", ""},
  };
  float bw = 700 * s, bh = 74 * s, y0 = v.y + v.h * 0.2f;
  for (int i = 0; i < NROWS; i++) {
    float h = i == BACK ? bh * 0.7f : bh;
    UI::button(items[i].label, cx - bw / 2, y0 + i * (bh + 12 * s), bw, h, i == sel, items[i].sub);
  }
  float py = y0 + NROWS * (bh + 12 * s) + 6 * s, pw = 980 * s;
  UI::panel(cx - pw / 2, py, pw, 128 * s, withA(WHITE, 0.1f));
  const char* lines[3] = {
      "CONNECT BY CODE: SWAP CODES WITH YOUR FRIEND (CHAT / MESSAGE), BOTH PRESS ENTER. NO SETUP NEEDED.",
      "STRICT SCHOOL / OFFICE WIFI? RUN  IRONVOW-RELAY  ON A SERVER OR PC BOTH CAN REACH (UDP 47821 OPEN),",
      "BOTH ENTER THE ADDRESS IT PRINTS AS RELAY SERVER, THEN CONNECT BY CODE. CTRL+V PASTES.",
  };
  for (int i = 0; i < 3; i++) UI::text(lines[i], cx, py + 30 * s + i * 32 * s, 13 * s, withA(WHITE, 0.7f), CENTER, 0.12f);
  if (!msg.empty()) UI::text(msg, cx, py + 150 * s, 18 * s, hex(0xff8a7a), CENTER, 0.14f);
  UI::hint(editing ? "TYPE     ENTER CONFIRM     ESC CANCEL" : "UP / DOWN SELECT     A / ENTER CHOOSE     B / ESC BACK", v);
}
