// OpenGL access: desktop uses GLFW's bundled system header (GL 1.1 entry points
// only, no extension loader needed); Android uses OpenGL ES 2.0.
#pragma once
#ifdef __ANDROID__
#include <GLES2/gl2.h>
#else
#include <GLFW/glfw3.h>
#endif

#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif
