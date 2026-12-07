#include "gl_backend.h"
#include "gl.h"

#ifndef __ANDROID__
namespace GLB {
bool init() { return true; }

void begin(float W, float H) {
  glMatrixMode(GL_PROJECTION); glLoadIdentity();
  glOrtho(0, W, H, 0, -1, 1);
  glMatrixMode(GL_MODELVIEW); glLoadIdentity();
  glDisable(GL_TEXTURE_2D);
  glEnable(GL_MULTISAMPLE);
  glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_COLOR_ARRAY);
}

void triangles(const float* v, int count) {
  glVertexPointer(2, GL_FLOAT, 6 * sizeof(float), v);
  glColorPointer(4, GL_FLOAT, 6 * sizeof(float), v + 2);
  glDrawArrays(GL_TRIANGLES, 0, count);
}
}  // namespace GLB

#else
#include <android/log.h>

namespace {
GLuint prog = 0;
GLint uScale = -1;
const GLuint A_POS = 0, A_COL = 1;

// Fixed-function GL clamps vertex colours before interpolation; do the same.
const char* VS =
    "attribute vec2 aPos;\n"
    "attribute vec4 aCol;\n"
    "uniform vec2 uScale;\n"
    "varying lowp vec4 vCol;\n"
    "void main() {\n"
    "  vCol = clamp(aCol, 0.0, 1.0);\n"
    "  gl_Position = vec4(aPos.x * uScale.x - 1.0, 1.0 - aPos.y * uScale.y, 0.0, 1.0);\n"
    "}\n";
const char* FS =
    "varying lowp vec4 vCol;\n"
    "void main() { gl_FragColor = vCol; }\n";

GLuint compile(GLenum type, const char* src) {
  GLuint s = glCreateShader(type);
  glShaderSource(s, 1, &src, nullptr);
  glCompileShader(s);
  GLint ok = 0;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[512] = {};
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    __android_log_print(ANDROID_LOG_ERROR, "ironvow", "shader: %s", log);
    glDeleteShader(s);
    return 0;
  }
  return s;
}
}  // namespace

namespace GLB {
bool init() {
  GLuint vs = compile(GL_VERTEX_SHADER, VS), fs = compile(GL_FRAGMENT_SHADER, FS);
  if (!vs || !fs) return false;
  prog = glCreateProgram();
  glAttachShader(prog, vs);
  glAttachShader(prog, fs);
  glBindAttribLocation(prog, A_POS, "aPos");
  glBindAttribLocation(prog, A_COL, "aCol");
  glLinkProgram(prog);
  glDeleteShader(vs);
  glDeleteShader(fs);
  GLint ok = 0;
  glGetProgramiv(prog, GL_LINK_STATUS, &ok);
  if (!ok) { __android_log_print(ANDROID_LOG_ERROR, "ironvow", "shader link failed"); return false; }
  uScale = glGetUniformLocation(prog, "uScale");
  return true;
}

void begin(float W, float H) {
  glUseProgram(prog);
  glUniform2f(uScale, 2.f / W, 2.f / H);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glEnableVertexAttribArray(A_POS);
  glEnableVertexAttribArray(A_COL);
}

void triangles(const float* v, int count) {
  glVertexAttribPointer(A_POS, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), v);
  glVertexAttribPointer(A_COL, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), v + 2);
  glDrawArrays(GL_TRIANGLES, 0, count);
}
}  // namespace GLB
#endif
