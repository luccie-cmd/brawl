// JNI bridge to IronvowActivity (java/dev/luccie/ironvow/IronvowActivity.java) and
// the Android side of Platform::.
#ifdef __ANDROID__
#include "droid.h"
#include <android/configuration.h>
#include <android/native_activity.h>
#include <android_native_app_glue.h>
#include <jni.h>
#include <mutex>
#include "../core/platform.h"

namespace {
android_app* gApp = nullptr;
JNIEnv* env = nullptr;  // the game thread's JNI environment (attached in attach())
std::mutex replyMtx;
int reply = 0;  // 1 entered, -1 cancelled
std::string replyText;

// Calls void IronvowActivity.<name>(<args>) on the activity; Java hops to its UI thread.
template <typename... A>
void callActivity(const char* name, const char* sig, A... args) {
  if (!gApp || !env) return;
  jobject act = gApp->activity->clazz;
  jclass cls = env->GetObjectClass(act);
  jmethodID m = cls ? env->GetMethodID(cls, name, sig) : nullptr;
  if (m) env->CallVoidMethod(act, m, args...);
  if (env->ExceptionCheck()) { env->ExceptionDescribe(); env->ExceptionClear(); }
  if (cls) env->DeleteLocalRef(cls);
}

jstring jstr(const std::string& s) { return env->NewStringUTF(s.c_str()); }
}  // namespace

// Called by the activity (UI thread) when the text box closes.
extern "C" JNIEXPORT void JNICALL Java_dev_luccie_ironvow_IronvowActivity_nativeTextResult(JNIEnv* e, jclass, jstring text,
                                                                                         jboolean ok) {
  std::string s;
  if (text) {
    const char* c = e->GetStringUTFChars(text, nullptr);
    if (c) { s = c; e->ReleaseStringUTFChars(text, c); }
  }
  std::lock_guard<std::mutex> lk(replyMtx);
  reply = ok ? 1 : -1;
  replyText = s;
}

namespace Droid {
void attach(android_app* app) {
  gApp = app;
  if (app) app->activity->vm->AttachCurrentThread(&env, nullptr);
  else env = nullptr;
}
android_app* app() { return gApp; }

float density() {
  if (!gApp || !gApp->config) return 1;
  int32_t dpi = AConfiguration_getDensity(gApp->config);
  if (dpi <= 0 || dpi == ACONFIGURATION_DENSITY_NONE || dpi == ACONFIGURATION_DENSITY_ANY) return 1;
  return dpi / 160.f;
}

void showTextBox(int kind, const std::string& title, const std::string& initial) {
  if (!env) return;
  jstring t = jstr(title), i = jstr(initial);
  callActivity("showTextBox", "(ILjava/lang/String;Ljava/lang/String;)V", (jint)kind, t, i);
  env->DeleteLocalRef(t);
  env->DeleteLocalRef(i);
}

void copyText(const std::string& s) {
  if (!env) return;
  jstring t = jstr(s);
  callActivity("copyText", "(Ljava/lang/String;)V", t);
  env->DeleteLocalRef(t);
}

void finish() { if (gApp) ANativeActivity_finish(gApp->activity); }
}  // namespace Droid

namespace Platform {
bool touch() { return true; }
void askText(TextKind kind, const std::string& title, const std::string& initial) {
  { std::lock_guard<std::mutex> lk(replyMtx); reply = 0; replyText.clear(); }
  Droid::showTextBox((int)kind, title, initial);
}
int textReply(std::string& out) {
  std::lock_guard<std::mutex> lk(replyMtx);
  int r = reply;
  if (r > 0) out = replyText;
  reply = 0;
  return r;
}
}  // namespace Platform
#endif
