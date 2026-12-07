// Android shell services: the native_app_glue app, screen density and the calls
// into the Java activity (dev.luccie.ironvow.IronvowActivity) for the text box,
// clipboard and closing the app.
#pragma once
#include <android/input.h>
#include <string>

struct android_app;

namespace Droid {
void attach(android_app* app);
android_app* app();
float density();  // pixels per dp
void showTextBox(int kind, const std::string& title, const std::string& initial);
void copyText(const std::string& s);
void finish();
}  // namespace Droid

namespace AndroidInput {
int32_t onEvent(const AInputEvent* e);  // 1 = handled
}
