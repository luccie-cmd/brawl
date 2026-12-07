// EGL display / context / surface for the activity's window (OpenGL ES 2.0, 4x MSAA
// when the device offers it). The context outlives window changes; only the surface
// is recreated when Android hands us a new window.
#pragma once
#include <android/native_window.h>

namespace Egl {
bool attach(ANativeWindow* w, bool& newContext);  // newContext: GL state must be rebuilt
void detach();                                    // window going away: drop the surface
bool ready();
void size(int& w, int& h);
bool swap();  // false: the context was lost, call reset() then attach() again
void reset(); // destroy surface and context
void shutdown();
}  // namespace Egl
