#include "input.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include "bindings.h"

namespace {
struct Dev {
  float mx = 0, my = 0, sx = 0, sy = 0;
  bool held[In::NB] = {}, prev[In::NB] = {};
  int rep[In::NB] = {};
  bool raw[Bind::PAD_CODES] = {}, rawPrev[Bind::PAD_CODES] = {};
  bool connected = false;
};
GLFWwindow* win = nullptr;
Dev devs[In::NDEV];
int pendingKey = -1, tickKey = -1;  // most recent key press (rebinding / text editing)
std::string pendingText, tickText;

// Menu keys are fixed so the UI can never become unreachable.
const std::vector<int> MENU_CONFIRM[2] = {{GLFW_KEY_ENTER, GLFW_KEY_SPACE}, {GLFW_KEY_KP_ENTER, GLFW_KEY_KP_0}};
const std::vector<int> MENU_BACK[2] = {{GLFW_KEY_ESCAPE, GLFW_KEY_BACKSPACE}, {GLFW_KEY_KP_DECIMAL}};
const std::vector<int> MENU_START[2] = {{GLFW_KEY_ESCAPE}, {GLFW_KEY_KP_ADD}};

bool anyKey(const std::vector<int>& keys) {
  for (int k : keys) if (glfwGetKey(win, k) == GLFW_PRESS) return true;
  return false;
}

void readKb(int p, Dev& d) {
  for (int b = 0; b < In::NB; b++) d.held[b] = anyKey(Bind::get(p, b));
  d.held[In::CONFIRM] = anyKey(MENU_CONFIRM[p]);
  d.held[In::BACK] = anyKey(MENU_BACK[p]);
  d.held[In::START] = anyKey(MENU_START[p]);
  d.mx = (d.held[In::R] ? 1.f : 0.f) - (d.held[In::L] ? 1.f : 0.f);
  d.my = (d.held[In::D] ? 1.f : 0.f) - (d.held[In::U] ? 1.f : 0.f);
  d.sx = d.sy = 0;
  d.connected = true;
}

bool readPad(int jid, Dev& d) {
  GLFWgamepadstate gs;
  if (!glfwJoystickPresent(jid) || !glfwJoystickIsGamepad(jid) || !glfwGetGamepadState(jid, &gs)) return false;
  auto ax = [&](int i) { float v = gs.axes[i]; return std::fabs(v) < 0.25f ? 0.f : v; };
  for (int i = 0; i < Bind::PAD_CODES; i++) d.rawPrev[i] = d.raw[i];
  for (int i = 0; i <= GLFW_GAMEPAD_BUTTON_LAST; i++) d.raw[i] = gs.buttons[i] == GLFW_PRESS;
  d.raw[Bind::PAD_LT] = gs.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] > 0.2f;
  d.raw[Bind::PAD_RT] = gs.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER] > 0.2f;
  const bool* r = d.raw;

  float mx = ax(GLFW_GAMEPAD_AXIS_LEFT_X), my = ax(GLFW_GAMEPAD_AXIS_LEFT_Y);
  if (r[GLFW_GAMEPAD_BUTTON_DPAD_LEFT]) mx = -1;
  if (r[GLFW_GAMEPAD_BUTTON_DPAD_RIGHT]) mx = 1;
  if (r[GLFW_GAMEPAD_BUTTON_DPAD_UP]) my = -1;
  if (r[GLFW_GAMEPAD_BUTTON_DPAD_DOWN]) my = 1;
  d.mx = mx; d.my = my;
  d.sx = ax(GLFW_GAMEPAD_AXIS_RIGHT_X); d.sy = ax(GLFW_GAMEPAD_AXIS_RIGHT_Y);
  for (int b = 0; b < In::NB; b++) {
    d.held[b] = false;
    for (int c : Bind::get(Bind::PAD, b)) if (c >= 0 && c < Bind::PAD_CODES && r[c]) d.held[b] = true;
  }
  d.held[In::CONFIRM] = r[GLFW_GAMEPAD_BUTTON_A] || r[GLFW_GAMEPAD_BUTTON_START];
  d.held[In::BACK] = r[GLFW_GAMEPAD_BUTTON_B] || r[GLFW_GAMEPAD_BUTTON_BACK];
  d.held[In::L] = mx < -0.5f; d.held[In::R] = mx > 0.5f; d.held[In::U] = my < -0.5f; d.held[In::D] = my > 0.5f;
  d.connected = true;
  return true;
}
}  // namespace

namespace In {
void init(GLFWwindow* w) { win = w; Bind::load(); }

void keyEvent(int key, int action) {
  if ((action == GLFW_PRESS || action == GLFW_REPEAT) && key != GLFW_KEY_UNKNOWN) pendingKey = key;
}

void textEvent(unsigned cp) {
  if (cp >= 32 && cp < 127 && pendingText.size() < 256) pendingText += (char)cp;
}

std::string typedText() { return tickText; }

bool ctrlHeld() {
  return win && (glfwGetKey(win, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS || glfwGetKey(win, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS);
}

void setClipboard(const std::string& s) { if (win) glfwSetClipboardString(win, s.c_str()); }

void poll() {
  tickKey = pendingKey;
  pendingKey = -1;
  tickText.swap(pendingText);
  pendingText.clear();
  for (int i = 0; i < NDEV; i++) {
    Dev& d = devs[i];
    for (int b = 0; b < NB; b++) d.prev[b] = d.held[b];
    if (i < 2) readKb(i, d);
    else if (!readPad(GLFW_JOYSTICK_1 + (i - 2), d)) { d = Dev(); continue; }
    for (int b = L; b <= D; b++) d.rep[b] = d.held[b] ? d.rep[b] + 1 : 0;
  }
}

int capturedKey() { return tickKey; }

int capturedPad() {
  for (int i = 2; i < NDEV; i++) {
    const Dev& d = devs[i];
    if (!d.connected) continue;
    for (int c = 0; c < Bind::PAD_CODES; c++) if (d.raw[c] && !d.rawPrev[c]) return c;
  }
  return -1;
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
  if (dev == 0) return "KEYBOARD P1";
  if (dev == 1) return "KEYBOARD P2";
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
    o.stance = s.my < -0.5f ? HIGH : s.my > 0.5f ? LOW : MID;  // keyboard: hold up / down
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
