// Ironvow on Android: NativeActivity entry point, app lifecycle and the same fixed
// 60 Hz simulation loop as the desktop main.cpp.
#ifdef __ANDROID__
#include <android_native_app_glue.h>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include "../core/audio.h"
#include "../core/input.h"
#include "../gfx/draw.h"
#include "../net/socket.h"
#include "../ui/app.h"
#include "android_audio.h"
#include "droid.h"
#include "egl_window.h"
#include "touch.h"

namespace {
struct Shell {
  bool resumed = false;
  bool quitting = false;
};

double now() {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

void openWindow(android_app* a) {
  bool fresh = false;
  if (a->window && Egl::attach(a->window, fresh) && fresh) D::init();  // new context: rebuild GL state
}

void onCmd(android_app* a, int32_t cmd) {
  Shell& sh = *(Shell*)a->userData;
  switch (cmd) {
    case APP_CMD_INIT_WINDOW: openWindow(a); break;
    case APP_CMD_TERM_WINDOW: Egl::detach(); break;
    case APP_CMD_RESUME: sh.resumed = true; AndroidAudio::setPaused(false); break;
    case APP_CMD_PAUSE: sh.resumed = false; AndroidAudio::setPaused(true); break;
    default: break;
  }
}

int32_t onInput(android_app*, AInputEvent* e) { return AndroidInput::onEvent(e); }

bool fightScreen(const App& app) { return app.id == ScreenId::Fight || app.id == ScreenId::NetFight; }

void render(App& app, android_app* a) {
  int w = 0, h = 0;
  Egl::size(w, h);
  if (w <= 0 || h <= 0) return;
  D::beginFrame(w, h, (float)w, (float)h);
  app.screen->draw(app, View{0, 0, (float)w, (float)h});
  Touch::layout((float)w, (float)h, Droid::density(), fightScreen(app));
  Touch::draw();
  D::endFrame();
  if (!Egl::swap()) {  // context lost: rebuild it on the same window
    Egl::reset();
    openWindow(a);
  }
}
}  // namespace

void android_main(android_app* a) {
  Shell sh;
  a->userData = &sh;
  a->onAppCmd = onCmd;
  a->onInputEvent = onInput;
  Droid::attach(a);
  // Settings (controls.cfg, online.cfg) live in the app's private storage.
  if (a->activity->internalDataPath) setenv("XDG_CONFIG_HOME", a->activity->internalDataPath, 1);

  Net::init();
  In::init(nullptr);
  Audio::init();
  App app;
  app.go(ScreenId::Title);

  const double STEP = 1.0 / 60.0;
  double acc = 0, last = now();
  while (!a->destroyRequested) {
    bool live = sh.resumed && Egl::ready() && !sh.quitting;
    int events = 0;
    android_poll_source* src = nullptr;
    int id = ALooper_pollOnce(live ? 0 : -1, nullptr, &events, (void**)&src);
    if (id >= 0 && src) src->process(a, src);
    if (id >= 0 || id == ALOOPER_POLL_CALLBACK || id == ALOOPER_POLL_WAKE) continue;  // drain pending events first
    if (!live) { last = now(); continue; }

    double t = now();
    acc += std::min(0.25, t - last);
    last = t;
    int n = 0;
    while (acc >= STEP && n < 5) {
      In::poll();
      app.screen->update(app);
      app.frame++;
      acc -= STEP; n++;
      if (app.quit) break;
    }
    if (n == 5) acc = 0;
    if (app.quit) { sh.quitting = true; Droid::finish(); continue; }
    render(app, a);
  }

  app.closeNet();
  app.game.reset();
  Net::shutdown();
  Audio::shutdown();
  Egl::shutdown();
  a->activity->vm->DetachCurrentThread();
  Droid::attach(nullptr);
}
#endif
