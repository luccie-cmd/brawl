// Online menu: quick match and room codes through the matchmaking server, plus
// direct host / join by address for LAN and VPN play.
#include <GLFW/glfw3.h>
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include "../core/audio.h"
#include "../core/bindings.h"
#include "../core/input.h"
#include "screens.h"
#include "widgets.h"

namespace {
enum Row { QUICK, CREATE, SERVER, JOIN, LAN_HOST, LAN_JOIN, BACK, NROWS };

std::string cfgFile(const char* name) {
  std::string p = Bind::path();
  size_t cut = p.find_last_of("/\\");
  return (cut == std::string::npos ? std::string() : p.substr(0, cut + 1)) + name;
}
bool addressChar(char c) { return std::isalnum((unsigned char)c) || std::strchr(".:-/@", c); }
}  // namespace

void OnlineScreen::enter(App& app) {
  sel = 0; t = 0; editing = false; msg.clear(); code.clear();
  static bool loaded = false;
  if (!loaded) {
    std::ifstream in(cfgFile("online.cfg"));
    std::getline(in, app.joinAddr);
    servers.load(cfgFile("servers.cfg"));
    loaded = true;
  }
  probe.start(servers.url());
  probeIn = 0;
  app.closeNet();
}

void OnlineScreen::update(App& app) {
  t++;
  probe.poll();
  if (probeIn > 0 && --probeIn == 0) probe.start(servers.url());
  auto picked = [&] { servers.save(); probeIn = 0; probe.start(servers.url()); Audio::confirm(); };
  // Every way of connecting ends in the lobby, which also shows progress and errors.
  auto start = [&](auto connect) {
    editing = false;
    probe.stop();
    app.net = std::make_unique<Session>();
    connect(*app.net);
    Audio::confirm();
    app.go(ScreenId::Lobby);
  };
  if (editing) {
    std::string& field = sel == JOIN ? code : sel == SERVER ? newServer : app.joinAddr;
    for (char c : In::typedText()) if (addressChar(c) && field.size() < 64) field += c;
    int key = In::capturedKey();
    if (key == GLFW_KEY_BACKSPACE && !field.empty()) field.pop_back();
    if (key == GLFW_KEY_ESCAPE) { editing = false; Audio::back(); }
    if (key != GLFW_KEY_ENTER && key != GLFW_KEY_KP_ENTER) return;
    if (sel == JOIN) {
      std::string room, url;
      if (!ServerList::parseInvite(code, room, url)) { msg = "THAT IS NOT A ROOM CODE - CHECK FOR TYPOS"; Audio::back(); return; }
      start([&](Session& s) { s.find(Find::Join, url, room); });
    } else if (sel == SERVER) {
      if (!servers.add(newServer)) { msg = "THAT IS NOT A SERVER ADDRESS"; Audio::back(); return; }
      editing = false; newServer.clear(); msg.clear();
      picked();
    } else if (!app.joinAddr.empty()) {
      std::ofstream(cfgFile("online.cfg")) << app.joinAddr << '\n';
      start([&](Session& s) { s.join(app.joinAddr); });
    }
    return;
  }
  if (In::anyNav(In::U) >= 0) { sel = (sel + NROWS - 1) % NROWS; Audio::ui(); }
  if (In::anyNav(In::D) >= 0) { sel = (sel + 1) % NROWS; Audio::ui(); }
  if (sel == SERVER) {
    int dx = (In::anyNav(In::R) >= 0 ? 1 : 0) - (In::anyNav(In::L) >= 0 ? 1 : 0);
    if (dx && servers.count() > 1) { servers.move(dx); servers.save(); probe.stop(); probeIn = 15; Audio::ui(); }
    if (In::capturedKey() == GLFW_KEY_DELETE && servers.removeSelected()) picked();
  }
  if (In::anyPressed(In::BACK) >= 0) { probe.stop(); Audio::back(); app.go(ScreenId::Mode); return; }
  int id = In::anyPressed(In::CONFIRM);
  if (id < 0) return;
  app.owner = id;
  msg.clear();
  switch (sel) {
    case QUICK: start([&](Session& s) { s.find(Find::Quick, servers.url()); }); break;
    case CREATE: start([&](Session& s) { s.find(Find::Create, servers.url()); }); break;
    case LAN_HOST: start([](Session& s) { s.host(Net::DEFAULT_PORT); }); break;
    case SERVER:
    case JOIN:
    case LAN_JOIN: editing = true; Audio::ui(); break;
    default: probe.stop(); Audio::back(); app.go(ScreenId::Mode); break;
  }
}

void OnlineScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 1);
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("ONLINE", cx, v.y + v.h * 0.1f, 84 * s, 8 * s);
  static const std::string me = Net::localIp() + ":" + std::to_string(Net::DEFAULT_PORT);
  auto field = [&](const std::string& val, int row, const char* empty) {
    if (editing && sel == row) return val + ((t / 20) % 2 == 0 ? "_" : " ") + "   (ENTER TO CONFIRM)";
    return val.empty() ? std::string(empty) : val;
  };
  std::string server = "SERVER: " + ServerList::shortName(servers.url()) + "  -  " + probe.text();
  std::string serverSub = editing && sel == SERVER ? "ADDRESS: " + field(newServer, SERVER, "")
                          : servers.count() > 1 ? "< > CHANGE     ENTER ADD ANOTHER     DEL REMOVE" : "USED WHEN YOU HOST - ENTER TO ADD ANOTHER";
  struct Item { std::string label; std::string sub; };
  Item items[NROWS] = {
      {"QUICK MATCH", "FIGHT WHOEVER IS LOOKING FOR A MATCH"},
      {"CREATE ROOM", "GET A 5-LETTER CODE FOR A FRIEND"},
      {server, serverSub},
      {"JOIN ROOM", field(code, JOIN, "TYPE YOUR FRIEND'S CODE")},
      {"HOST ON THIS NETWORK", "LAN ADDRESS: " + me},
      {"JOIN BY ADDRESS", field(app.joinAddr, LAN_JOIN, "SAME NETWORK OR VPN")},
      {"BACK", ""},
  };
  float bw = 760 * s, bh = 70 * s, y0 = v.y + v.h * 0.19f;
  for (int i = 0; i < NROWS; i++)
    UI::button(items[i].label, cx - bw / 2, y0 + i * (bh + 14 * s), bw, i == BACK ? bh * 0.7f : bh, i == sel, items[i].sub);
  if (!msg.empty()) UI::text(msg, cx, y0 + NROWS * (bh + 14 * s) + 14 * s, 18 * s, hex(0xff8a7a), CENTER, 0.14f);
  UI::hint(editing ? "TYPE OR CTRL+V     ENTER CONNECT     ESC CANCEL" : "UP / DOWN SELECT     A / ENTER CHOOSE     B / ESC BACK", v);
}
