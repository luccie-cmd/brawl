// Online menu: quick match and room codes through the matchmaking server, plus
// direct host / join by address for LAN and VPN play.
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include "../core/audio.h"
#include "../core/bindings.h"
#include "../core/input.h"
#include "../core/keys.h"
#include "../core/platform.h"
#include "screens.h"
#include "widgets.h"

namespace {
enum Row { QUICK, CREATE, JOIN, LAN_HOST, LAN_JOIN, BACK, NROWS };

std::string cfgFile() {
  std::string p = Bind::path();
  size_t cut = p.find_last_of("/\\");
  return (cut == std::string::npos ? std::string() : p.substr(0, cut + 1)) + "online.cfg";
}
bool addressChar(char c) { return std::isalnum((unsigned char)c) || c == '.' || c == ':' || c == '-'; }
}  // namespace

void OnlineScreen::enter(App& app) {
  sel = 0; t = 0; editing = false; msg.clear(); code.clear();
  static bool loaded = false;
  if (!loaded) { std::ifstream in(cfgFile()); std::getline(in, app.joinAddr); loaded = true; }
  app.closeNet();
}

void OnlineScreen::update(App& app) {
  t++;
  // Every way of connecting ends in the lobby, which also shows progress and errors.
  auto start = [&](auto connect) {
    editing = false;
    app.net = std::make_unique<Session>();
    connect(*app.net);
    Audio::confirm();
    app.go(ScreenId::Lobby);
  };
  if (editing) {
    std::string& field = sel == JOIN ? code : app.joinAddr;
    auto type = [&](char c) {
      char u = (char)std::toupper((unsigned char)c);
      if (sel == JOIN) { if (std::strchr(Online::CODE_CHARS, u) && field.size() < (size_t)Online::CODE_LEN) field += u; }
      else if (addressChar(c) && field.size() < 48) field += c;
    };
    std::string reply;  // from the platform text box (Android)
    int boxed = Platform::textReply(reply);
    if (boxed < 0) { editing = false; Audio::back(); return; }
    if (boxed > 0) { field.clear(); for (char c : reply) type(c); }
    for (char c : In::typedText()) type(c);
    int key = In::capturedKey();
    if (key == GLFW_KEY_BACKSPACE && !field.empty()) field.pop_back();
    if (key == GLFW_KEY_ESCAPE) { editing = false; Audio::back(); }
    if (boxed <= 0 && key != GLFW_KEY_ENTER && key != GLFW_KEY_KP_ENTER) return;
    if (sel == JOIN) {
      if (code.size() != (size_t)Online::CODE_LEN) { msg = "ROOM CODES HAVE 5 CHARACTERS"; Audio::back(); return; }
      start([&](Session& s) { s.find(Find::Join, code); });
    } else if (!app.joinAddr.empty()) {
      std::ofstream(cfgFile()) << app.joinAddr << '\n';
      start([&](Session& s) { s.join(app.joinAddr); });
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
    case QUICK: start([](Session& s) { s.find(Find::Quick); }); break;
    case CREATE: start([](Session& s) { s.find(Find::Create); }); break;
    case LAN_HOST: start([](Session& s) { s.host(Net::DEFAULT_PORT); }); break;
    case JOIN:
      editing = true; Audio::ui();
      Platform::askText(Platform::ROOM_CODE, "ROOM CODE", code);
      break;
    case LAN_JOIN:
      editing = true; Audio::ui();
      Platform::askText(Platform::ADDRESS, "ADDRESS (IP:PORT)", app.joinAddr);
      break;
    default: Audio::back(); app.go(ScreenId::Mode); break;
  }
}

void OnlineScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 1);
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("ONLINE", cx, v.y + v.h * 0.1f, 84 * s, 8 * s);
  static const std::string me = Net::localIp() + ":" + std::to_string(Net::DEFAULT_PORT);
  auto field = [&](const std::string& val, int row, const char* empty) {
    if (editing && sel == row) return val + ((t / 20) % 2 == 0 ? "_" : " ") + "   (ENTER TO CONNECT)";
    return val.empty() ? std::string(empty) : val;
  };
  struct Item { const char* label; std::string sub; };
  Item items[NROWS] = {
      {"QUICK MATCH", "FIGHT WHOEVER IS LOOKING FOR A MATCH"},
      {"CREATE ROOM", "GET A 5-LETTER CODE FOR A FRIEND"},
      {"JOIN ROOM", field(code, JOIN, "TYPE YOUR FRIEND'S CODE")},
      {"HOST ON THIS NETWORK", "LAN ADDRESS: " + me},
      {"JOIN BY ADDRESS", field(app.joinAddr, LAN_JOIN, "SAME NETWORK OR VPN")},
      {"BACK", ""},
  };
  float bw = 700 * s, bh = 78 * s, y0 = v.y + v.h * 0.2f;
  for (int i = 0; i < NROWS; i++)
    UI::button(items[i].label, cx - bw / 2, y0 + i * (bh + 14 * s), bw, i == BACK ? bh * 0.7f : bh, i == sel, items[i].sub);
  if (!msg.empty()) UI::text(msg, cx, y0 + NROWS * (bh + 14 * s) + 14 * s, 18 * s, hex(0xff8a7a), CENTER, 0.14f);
  if (editing && Platform::touch()) UI::hint("ENTER THE TEXT IN THE BOX     CANCEL TO GO BACK", v);
  else UI::hint(editing ? "TYPE OR CTRL+V     ENTER CONNECT     ESC CANCEL" : "UP / DOWN SELECT     A / ENTER CHOOSE     B / ESC BACK", v);
}
