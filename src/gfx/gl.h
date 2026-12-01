// OpenGL access through GLFW's bundled system header (GL 1.1 entry points only —
// no extension loader needed).
#pragma once
#include <GLFW/glfw3.h>

#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif
