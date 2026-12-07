#ifdef __ANDROID__
#include "egl_window.h"
#include <EGL/egl.h>
#include <android/log.h>
#include <initializer_list>

namespace {
EGLDisplay display = EGL_NO_DISPLAY;
EGLConfig config = nullptr;
EGLContext context = EGL_NO_CONTEXT;
EGLSurface surface = EGL_NO_SURFACE;

bool chooseConfig() {
  for (int samples : {4, 0}) {
    const EGLint attrs[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                            EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_DEPTH_SIZE, 0,
                            EGL_SAMPLE_BUFFERS, samples ? 1 : 0, EGL_SAMPLES, samples, EGL_NONE};
    EGLint n = 0;
    if (eglChooseConfig(display, attrs, &config, 1, &n) && n > 0) return true;
  }
  return false;
}
}  // namespace

namespace Egl {
bool attach(ANativeWindow* w, bool& newContext) {
  newContext = false;
  if (display == EGL_NO_DISPLAY) {
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr)) { display = EGL_NO_DISPLAY; return false; }
  }
  if (!config && !chooseConfig()) { __android_log_print(ANDROID_LOG_ERROR, "ironvow", "no EGL config"); return false; }
  if (context == EGL_NO_CONTEXT) {
    const EGLint ctxAttrs[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctxAttrs);
    if (context == EGL_NO_CONTEXT) return false;
    newContext = true;
  }
  EGLint format = 0;
  eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &format);
  ANativeWindow_setBuffersGeometry(w, 0, 0, format);
  surface = eglCreateWindowSurface(display, config, w, nullptr);
  if (surface == EGL_NO_SURFACE) return false;
  if (!eglMakeCurrent(display, surface, surface, context)) { detach(); return false; }
  eglSwapInterval(display, 1);
  return true;
}

void detach() {
  if (display == EGL_NO_DISPLAY) return;
  eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  if (surface != EGL_NO_SURFACE) eglDestroySurface(display, surface);
  surface = EGL_NO_SURFACE;
}

bool ready() { return surface != EGL_NO_SURFACE; }

void size(int& w, int& h) {
  EGLint ew = 0, eh = 0;
  eglQuerySurface(display, surface, EGL_WIDTH, &ew);
  eglQuerySurface(display, surface, EGL_HEIGHT, &eh);
  w = ew; h = eh;
}

bool swap() {
  if (eglSwapBuffers(display, surface)) return true;
  EGLint err = eglGetError();
  return err != EGL_CONTEXT_LOST && err != EGL_BAD_CONTEXT;
}

void reset() {
  detach();
  if (context != EGL_NO_CONTEXT) eglDestroyContext(display, context);
  context = EGL_NO_CONTEXT;
}

void shutdown() {
  reset();
  if (display != EGL_NO_DISPLAY) eglTerminate(display);
  display = EGL_NO_DISPLAY;
  config = nullptr;
}
}  // namespace Egl
#endif
