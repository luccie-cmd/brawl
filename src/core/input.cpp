#include "input.h"
#include <GLFW/glfw3.h>
#include <cmath>

namespace {
struct Dev {
  float mx = 0, my = 0, sx = 0, sy = 0;
  bool held[In::NB] = {}, prev[In::NB] = {};
  int rep[In::NB] = {};
  bool connected = false;
};
GLFWwindow* win = nullptr;
Dev devs[In::NDEV];

struct KeyMap { std::vector<int> k[In::NB]; };
KeyMap kmaps[2];

void setupKeys() {
  KeyMap& a = kmaps[0];
  a.k[In::L] = {GLFW_KEY_A}; a.k[In::R] = {GLFW_KEY_D}; a.k[In::U] = {GLFW_KEY_W}; a.k[In::D] = {GLFW_KEY_S};
  a.k[In::JUMP] = {GLFW_KEY_SPACE}; a.k[In::LIGHT] = {GLFW_KEY_J}; a.k[In::HEAVY] = {GLFW_KEY_K};
  a.k[In::DODGE] = {GLFW_KEY_L}; a.k[In::GB] = {GLFW_KEY_I}; a.k[In::GUARD] = {GLFW_KEY_LEFT_SHIFT};
  a.k[In::START] = {GLFW_KEY_ESCAPE}; a.k[In::CONFIRM] = {GLFW_KEY_ENTER, GLFW_KEY_SPACE, GLFW_KEY_J};
  a.k[In::BACK] = {GLFW_KEY_ESCAPE, GLFW_KEY_BACKSPACE};
  KeyMap& b = kmaps[1];
  b.k[In::L] = {GLFW_KEY_LEFT}; b.k[In::R] = {GLFW_KEY_RIGHT}; b.k[In::U] = {GLFW_KEY_UP}; b.k[In::D] = {GLFW_KEY_DOWN};
  b.k[In::JUMP] = {GLFW_KEY_KP_0}; b.k[In::LIGHT] = {GLFW_KEY_KP_1}; b.k[In::HEAVY] = {GLFW_KEY_KP_2};
  b.k[In::DODGE] = {GLFW_KEY_KP_3}; b.k[In::GB] = {GLFW_KEY_KP_5}; b.k[In::GUARD] = {GLFW_KEY_RIGHT_SHIFT, GLFW_KEY_KP_4};
  b.k[In::START] = {GLFW_KEY_KP_ADD}; b.k[In::CONFIRM] = {GLFW_KEY_KP_0, GLFW_KEY_KP_ENTER, GLFW_KEY_KP_1};
  b.k[In::BACK] = {GLFW_KEY_KP_DECIMAL, GLFW_KEY_KP_3};
}

void readKb(const KeyMap& m, Dev& d) {
  auto h = [&](int b) {
    for (int key : m.k[b]) if (glfwGetKey(win, key) == GLFW_PRESS) return true;
    return false;
  };
  for (int b = 0; b < In::NB; b++) d.held[b] = h(b);
  d.mx = (d.held[In::R] ? 1.f : 0.f) - (d.held[In::L] ? 1.f : 0.f);
  d.my = (d.held[In::D] ? 1.f : 0.f) - (d.held[In::U] ? 1.f : 0.f);
  d.sx = d.sy = 0;
  d.connected = true;
}

bool readPad(int jid, Dev& d) {
  GLFWgamepadstate gs;
  if (!glfwJoystickPresent(jid) || !glfwJoystickIsGamepad(jid) || !glfwGetGamepadState(jid, &gs)) return false;
  auto ax = [&](int i) { float v = gs.axes[i]; return std::fabs(v) < 0.25f ? 0.f : v; };
  auto bt = [&](int i) { return gs.buttons[i] == GLFW_PRESS; };
  float mx = ax(GLFW_GAMEPAD_AXIS_LEFT_X), my = ax(GLFW_GAMEPAD_AXIS_LEFT_Y);
  if (bt(GLFW_GAMEPAD_BUTTON_DPAD_LEFT)) mx = -1;
  if (bt(GLFW_GAMEPAD_BUTTON_DPAD_RIGHT)) mx = 1;
  if (bt(GLFW_GAMEPAD_BUTTON_DPAD_UP)) my = -1;
  if (bt(GLFW_GAMEPAD_BUTTON_DPAD_DOWN)) my = 1;
  d.mx = mx; d.my = my;
  d.sx = ax(GLFW_GAMEPAD_AXIS_RIGHT_X); d.sy = ax(GLFW_GAMEPAD_AXIS_RIGHT_Y);
  bool lt = gs.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] > 0.2f, rt = gs.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER] > 0.2f;
  bool* H = d.held;
  H[In::JUMP] = bt(GLFW_GAMEPAD_BUTTON_A); H[In::DODGE] = bt(GLFW_GAMEPAD_BUTTON_B);
  H[In::LIGHT] = bt(GLFW_GAMEPAD_BUTTON_X); H[In::HEAVY] = bt(GLFW_GAMEPAD_BUTTON_Y);
  H[In::GB] = bt(GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER) || rt;
  H[In::GUARD] = bt(GLFW_GAMEPAD_BUTTON_LEFT_BUMPER) || lt;
  H[In::START] = bt(GLFW_GAMEPAD_BUTTON_START);
  H[In::CONFIRM] = bt(GLFW_GAMEPAD_BUTTON_A) || bt(GLFW_GAMEPAD_BUTTON_START);
  H[In::BACK] = bt(GLFW_GAMEPAD_BUTTON_B) || bt(GLFW_GAMEPAD_BUTTON_BACK);
  H[In::L] = mx < -0.5f; H[In::R] = mx > 0.5f; H[In::U] = my < -0.5f; H[In::D] = my > 0.5f;
  d.connected = true;
  return true;
}
}  // namespace

namespace In {
void init(GLFWwindow* w) { win = w; setupKeys(); }

void poll() {
  for (int i = 0; i < NDEV; i++) {
    Dev& d = devs[i];
    for (int b = 0; b < NB; b++) d.prev[b] = d.held[b];
    if (i < 2) readKb(kmaps[i], d);
    else if (!readPad(GLFW_JOYSTICK_1 + (i - 2), d)) { d = Dev(); continue; }
    for (int b = L; b <= D; b++) d.rep[b] = d.held[b] ? d.rep[b] + 1 : 0;
  }
}

bool held(int dev, int b) { return dev >= 0 && dev < NDEV && devs[dev].held[b]; }
bool pressed(int dev, int b) { return dev >= 0 && dev < NDEV && devs[dev].held[b] && !devs[dev].prev[b]; }
bool nav(int dev, int b) {
  if (pressed(dev, b)) return true;
  if (dev < 0 || dev >= NDEV) return false;
  int r = devs[dev].rep[b];
  return r > 20 && r % 6 == 0;
}
std::vector<int> active() {
  std::vector<int> v;
  for (int i = 0; i < NDEV; i++) if (devs[i].connected) v.push_back(i);
  return v;
}
int anyPressed(int b) { for (int d : active()) if (pressed(d, b)) return d; return -1; }
int anyNav(int b) { for (int d : active()) if (nav(d, b)) return d; return -1; }
int padCount() { int n = 0; for (int i = 2; i < NDEV; i++) n += devs[i].connected; return n; }

std::string label(int dev) {
  if (dev == 0) return "KEYBOARD - WASD";
  if (dev == 1) return "KEYBOARD - ARROWS";
  return "CONTROLLER " + std::to_string(dev - 1);
}
const char* confirmHint(int dev) { return dev == 0 ? "ENTER" : dev == 1 ? "NUM 0" : dev >= 2 ? "A" : "A / ENTER"; }

Intent intent(int dev) {
  Intent o;
  if (dev < 0 || dev >= NDEV || !devs[dev].connected) return o;
  const Dev& s = devs[dev];
  o.mx = s.mx; o.my = s.my;
  o.jump = pressed(dev, JUMP); o.light = pressed(dev, LIGHT); o.heavy = pressed(dev, HEAVY);
  o.dodge = pressed(dev, DODGE); o.gb = pressed(dev, GB); o.guard = s.held[GUARD];
  o.downP = o.jump && s.my > 0.5f;
  if (dev < 2) {
    o.stance = s.my < -0.5f ? HIGH : s.my > 0.5f ? LOW : MID;  // keyboard: hold W / S
  } else {
    float m = std::hypot(s.sx, s.sy);
    if (m > 0.6f) o.stance = s.sy < -0.45f ? HIGH : s.sy > 0.45f ? LOW : MID;
    else if (o.guard) {
      if (s.my < -0.6f) o.stance = HIGH;
      else if (s.my > 0.6f) o.stance = LOW;
      else if (std::fabs(s.mx) > 0.85f && std::fabs(s.my) < 0.3f) o.stance = MID;
    }
  }
  return o;
}
}  // namespace In
