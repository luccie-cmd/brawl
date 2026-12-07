// Key and gamepad codes. The game stores bindings as GLFW codes on every platform;
// Android only takes the constants from GLFW's header and links no GLFW code.
#pragma once
#ifdef __ANDROID__
#define GLFW_INCLUDE_NONE
#endif
#include <GLFW/glfw3.h>
