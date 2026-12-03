// Ironvow — entry point: window, GL context, fixed 60 Hz simulation loop.
#include <algorithm>
#include <cstdio>
#include "core/audio.h"
#include "core/input.h"
#include "debug.h"
#include "gfx/draw.h"
#include "gfx/gl.h"
#include "net/relay.h"
#include "net/socket.h"
#include "ui/app.h"

namespace {
GLFWwindow* window = nullptr;
int winX = 100, winY = 100, winW = 1600, winH = 900;

void toggleFullscreen() {
  GLFWmonitor* mon = glfwGetWindowMonitor(window);
  if (mon) {
    glfwSetWindowMonitor(window, nullptr, winX, winY, winW, winH, 0);
  } else {
    glfwGetWindowPos(window, &winX, &winY);
    glfwGetWindowSize(window, &winW, &winH);
    GLFWmonitor* m = glfwGetPrimaryMonitor();
    const GLFWvidmode* vm = glfwGetVideoMode(m);
    glfwSetWindowMonitor(window, m, 0, 0, vm->width, vm->height, vm->refreshRate);
  }
}

void onKey(GLFWwindow* w, int key, int, int action, int mods) {
  if (key == GLFW_KEY_F11 && action == GLFW_PRESS) toggleFullscreen();
  if (key == GLFW_KEY_V && action == GLFW_PRESS && (mods & GLFW_MOD_CONTROL)) {  // paste
    if (const char* clip = glfwGetClipboardString(w)) for (const char* c = clip; *c; c++) In::textEvent((unsigned char)*c);
    return;
  }
  In::keyEvent(key, action);
}

void onChar(GLFWwindow*, unsigned cp) { In::textEvent(cp); }

ScreenId sceneId(const std::string& s) {
  if (s == "mode") return ScreenId::Mode;
  if (s == "help") return ScreenId::Help;
  if (s == "controls") return ScreenId::Controls;
  if (s == "online") return ScreenId::Online;
  if (s == "code") return ScreenId::Code;
  if (s == "select") return ScreenId::Select;
  if (s == "stage") return ScreenId::StageSel;
  return ScreenId::Title;
}
}  // namespace

int main(int argc, char** argv) {
  Options opt = parseOptions(argc, argv);
  if (opt.relayPort) return Relay::runServer((uint16_t)opt.relayPort);  // headless relay mode
  if (!glfwInit()) { std::fprintf(stderr, "Failed to initialise GLFW\n"); return 1; }
  glfwWindowHint(GLFW_SAMPLES, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
  if (const GLFWvidmode* vm = glfwGetVideoMode(glfwGetPrimaryMonitor())) {
    if (vm->width < 1700 || vm->height < 1000) { winW = vm->width * 85 / 100; winH = winW * 9 / 16; }
  }
  window = glfwCreateWindow(winW, winH, "Ironvow", opt.fullscreen ? glfwGetPrimaryMonitor() : nullptr, nullptr);
  if (!window) { std::fprintf(stderr, "Failed to create window\n"); glfwTerminate(); return 1; }
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);
  glfwSetKeyCallback(window, onKey);
  glfwSetCharCallback(window, onChar);

  D::init();
  Net::init();
  In::init(window);
  Audio::init();

  App app;
  if (opt.demo || opt.scene == "fight") {
    app.cfg.players[0] = {((opt.chars[0] % NCHARS) + NCHARS) % NCHARS, -1, true};
    app.cfg.players[1] = {((opt.chars[1] % NCHARS) + NCHARS) % NCHARS, -1, true};
    app.cfg.stage = opt.stage % NSTAGES;
    app.cfg.level = 2;
    app.startMatch();
  } else if (opt.host || !opt.join.empty()) {
    app.net = std::make_unique<Session>();
    bool ok = opt.host ? app.net->host(Net::DEFAULT_PORT) : app.net->join(opt.join);
    if (!opt.host) app.joinAddr = opt.join;
    app.go(ok ? ScreenId::Lobby : ScreenId::Online);
  } else {
    app.go(sceneId(opt.scene));
  }
  for (int i = 0; i < opt.ticks; i++) { In::poll(); app.screen->update(app); app.frame++; }

  const double STEP = 1.0 / 60.0;
  double acc = 0, last = glfwGetTime();
  int rendered = 0;
  while (!glfwWindowShouldClose(window) && !app.quit) {
    glfwPollEvents();
    double now = glfwGetTime();
    acc += std::min(0.25, now - last);
    last = now;
    int n = 0;
    while (acc >= STEP && n < 5) {
      In::poll();
      app.screen->update(app);
      app.frame++;
      acc -= STEP; n++;
      if (app.quit) break;
    }
    if (n == 5) acc = 0;

    int fbw, fbh, ww, wh;
    glfwGetFramebufferSize(window, &fbw, &fbh);
    glfwGetWindowSize(window, &ww, &wh);
    if (ww <= 0 || wh <= 0) continue;  // minimised
    D::beginFrame(fbw, fbh, (float)ww, (float)wh);
    app.screen->draw(app, View{0, 0, (float)ww, (float)wh});
    D::endFrame();
    bool launchNow = false;
    if (opt.shotOnLaunch && app.game)
      for (const Fighter& f : app.game->fighters) launchNow |= f.state == St::Hitstun && f.stunKb >= 25 && f.t == 14;
    if (!opt.shot.empty() && ++rendered > opt.shotDelay && (!opt.shotOnLaunch || launchNow)) { saveScreenshot(opt.shot, fbw, fbh); break; }
    glfwSwapBuffers(window);
  }

  app.closeNet();
  app.game.reset();
  Net::shutdown();
  Audio::shutdown();
  glfwDestroyWindow(window);
  glfwTerminate();
  return 0;
}
