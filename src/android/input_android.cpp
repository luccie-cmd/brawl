// Android input behind the same In:: API as desktop. Devices: 0 = touch screen plus
// a hardware keyboard's P1 keys, 1 = hardware keyboard P2 keys (once one is used),
// 2..5 = gamepads. Presses shorter than a tick still count for one poll.
#ifdef __ANDROID__
#include <cmath>
#include "../core/bindings.h"
#include "../core/input.h"
#include "../core/keys.h"
#include "droid.h"
#include "keymap.h"
#include "touch.h"

namespace {
struct Dev {
  float mx = 0, my = 0;
  bool held[In::NB] = {}, prev[In::NB] = {};
  int rep[In::NB] = {};
  bool raw[Bind::PAD_CODES] = {}, rawPrev[Bind::PAD_CODES] = {};
  bool connected = false;
};
struct Pad {
  int id = -1;  // Android input device id, -1 = free slot
  bool btn[Bind::PAD_CODES] = {}, latch[Bind::PAD_CODES] = {};
  float lx = 0, ly = 0, hx = 0, hy = 0, lt = 0, rt = 0;
};
constexpr int NKEYS = GLFW_KEY_LAST + 1;
Dev devs[In::NDEV];
Pad pads[In::NDEV - 2];
bool keyDown[NKEYS] = {}, keyLatch[NKEYS] = {}, kbSeen = false;
int pendingKey = -1, tickKey = -1;
std::string pendingText, tickText;
Touch::State touch;

const std::vector<int> MENU_CONFIRM[2] = {{GLFW_KEY_ENTER, GLFW_KEY_SPACE}, {GLFW_KEY_KP_ENTER, GLFW_KEY_KP_0}};
const std::vector<int> MENU_BACK[2] = {{GLFW_KEY_ESCAPE, GLFW_KEY_BACKSPACE}, {GLFW_KEY_KP_DECIMAL}};
const std::vector<int> MENU_START[2] = {{GLFW_KEY_ESCAPE}, {GLFW_KEY_KP_ADD}};

bool key(int k) { return k >= 0 && k < NKEYS && (keyDown[k] || keyLatch[k]); }
bool anyKey(const std::vector<int>& keys) {
  for (int k : keys) if (key(k)) return true;
  return false;
}

void readKb(int p, Dev& d) {
  for (int b = 0; b < In::NB; b++) d.held[b] = anyKey(Bind::get(p, b));
  d.held[In::CONFIRM] = anyKey(MENU_CONFIRM[p]);
  d.held[In::BACK] = anyKey(MENU_BACK[p]);
  d.held[In::START] = anyKey(MENU_START[p]);
  d.mx = (d.held[In::R] ? 1.f : 0.f) - (d.held[In::L] ? 1.f : 0.f);
  d.my = (d.held[In::D] ? 1.f : 0.f) - (d.held[In::U] ? 1.f : 0.f);
  if (p == 0) {  // the touch controls drive player 1 too
    for (int b = 0; b < In::NB; b++) d.held[b] = d.held[b] || touch.held[b];
    if (touch.mx != 0 || touch.my != 0) { d.mx = touch.mx; d.my = touch.my; }
  }
  d.connected = p == 0 || kbSeen;
}

bool readPad(Pad& pad, Dev& d) {
  if (pad.id < 0) return false;
  auto dz = [](float v) { return std::fabs(v) < 0.25f ? 0.f : v; };
  for (int i = 0; i < Bind::PAD_CODES; i++) { d.rawPrev[i] = d.raw[i]; d.raw[i] = pad.btn[i] || pad.latch[i]; pad.latch[i] = false; }
  bool* r = d.raw;
  r[GLFW_GAMEPAD_BUTTON_DPAD_LEFT] |= pad.hx < -0.5f;
  r[GLFW_GAMEPAD_BUTTON_DPAD_RIGHT] |= pad.hx > 0.5f;
  r[GLFW_GAMEPAD_BUTTON_DPAD_UP] |= pad.hy < -0.5f;
  r[GLFW_GAMEPAD_BUTTON_DPAD_DOWN] |= pad.hy > 0.5f;
  r[Bind::PAD_LT] |= pad.lt > 0.2f;
  r[Bind::PAD_RT] |= pad.rt > 0.2f;

  float mx = dz(pad.lx), my = dz(pad.ly);
  if (r[GLFW_GAMEPAD_BUTTON_DPAD_LEFT]) mx = -1;
  if (r[GLFW_GAMEPAD_BUTTON_DPAD_RIGHT]) mx = 1;
  if (r[GLFW_GAMEPAD_BUTTON_DPAD_UP]) my = -1;
  if (r[GLFW_GAMEPAD_BUTTON_DPAD_DOWN]) my = 1;
  d.mx = mx; d.my = my;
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

Pad* padFor(int deviceId) {
  for (Pad& p : pads) if (p.id == deviceId) return &p;
  for (Pad& p : pads) if (p.id < 0) { p = Pad(); p.id = deviceId; return &p; }
  return nullptr;  // more than four controllers
}

bool isPad(int32_t src) {
  return (src & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD || (src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK;
}

int32_t padKey(const AInputEvent* e, int code, bool down) {
  int c = Keymap::padButton(code);
  if (c < 0) return 0;
  Pad* p = padFor(AInputEvent_getDeviceId(e));
  if (!p) return 1;
  p->btn[c] = down;
  if (down) { p->latch[c] = true; Touch::otherInput(); }
  return 1;
}

int32_t padMotion(const AInputEvent* e) {
  Pad* p = padFor(AInputEvent_getDeviceId(e));
  if (!p) return 1;
  auto ax = [&](int32_t a) { return AMotionEvent_getAxisValue(e, a, 0); };
  p->lx = ax(AMOTION_EVENT_AXIS_X); p->ly = ax(AMOTION_EVENT_AXIS_Y);
  p->hx = ax(AMOTION_EVENT_AXIS_HAT_X); p->hy = ax(AMOTION_EVENT_AXIS_HAT_Y);
  p->lt = std::fmax(ax(AMOTION_EVENT_AXIS_LTRIGGER), ax(AMOTION_EVENT_AXIS_BRAKE));
  p->rt = std::fmax(ax(AMOTION_EVENT_AXIS_RTRIGGER), ax(AMOTION_EVENT_AXIS_GAS));
  if (std::fabs(p->lx) > 0.5f || std::fabs(p->ly) > 0.5f || std::fabs(p->hx) > 0.5f || std::fabs(p->hy) > 0.5f) Touch::otherInput();
  return 1;
}

int32_t keyboardKey(const AInputEvent* e, int code, bool down) {
  int k = Keymap::glfwKey(code);
  if (k < 0) return 0;  // volume, media keys...: leave them to the system
  keyDown[k] = down;
  if (down) {
    keyLatch[k] = true;
    pendingKey = k;
    bool shift = (AKeyEvent_getMetaState(e) & AMETA_SHIFT_ON) != 0;
    if (char c = Keymap::typed(code, shift)) if (pendingText.size() < 256) pendingText += c;
    if (code != AKEYCODE_BACK) { kbSeen = true; Touch::otherInput(); }
  }
  return 1;
}
}  // namespace

namespace AndroidInput {
int32_t onEvent(const AInputEvent* e) {
  int32_t src = AInputEvent_getSource(e);
  if (AInputEvent_getType(e) == AINPUT_EVENT_TYPE_KEY) {
    int32_t act = AKeyEvent_getAction(e);
    if (act != AKEY_EVENT_ACTION_DOWN && act != AKEY_EVENT_ACTION_UP) return 0;
    int code = AKeyEvent_getKeyCode(e);
    bool down = act == AKEY_EVENT_ACTION_DOWN;
    if (isPad(src) && Keymap::padButton(code) >= 0) return padKey(e, code, down);
    return keyboardKey(e, code, down);
  }
  if (AInputEvent_getType(e) != AINPUT_EVENT_TYPE_MOTION) return 0;
  if ((src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK) return padMotion(e);
  return Touch::event(e) ? 1 : 0;
}
}  // namespace AndroidInput

namespace In {
void init(GLFWwindow*) { Bind::load(); }
void keyEvent(int, int) {}
void textEvent(unsigned cp) { if (cp >= 32 && cp < 127 && pendingText.size() < 256) pendingText += (char)cp; }
std::string typedText() { return tickText; }
bool ctrlHeld() { return key(GLFW_KEY_LEFT_CONTROL) || key(GLFW_KEY_RIGHT_CONTROL); }
void setClipboard(const std::string& s) { Droid::copyText(s); }

void poll() {
  tickKey = pendingKey;
  pendingKey = -1;
  tickText.swap(pendingText);
  pendingText.clear();
  Touch::read(touch);
  for (int i = 0; i < NDEV; i++) {
    Dev& d = devs[i];
    for (int b = 0; b < NB; b++) d.prev[b] = d.held[b];
    if (i < 2) readKb(i, d);
    else if (!readPad(pads[i - 2], d)) { d = Dev(); continue; }
    for (int b = L; b <= D; b++) d.rep[b] = d.held[b] ? d.rep[b] + 1 : 0;
  }
  for (bool& l : keyLatch) l = false;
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
  if (dev == 0) return kbSeen ? "TOUCH / KEYBOARD P1" : "TOUCH SCREEN";
  if (dev == 1) return "KEYBOARD P2";
  return "CONTROLLER " + std::to_string(dev - 1);
}
const char* confirmHint(int dev) { return dev == 1 ? "NUM 0" : "A"; }

Intent intent(int dev) {
  Intent o;
  if (dev < 0 || dev >= NDEV || !devs[dev].connected) return o;
  const Dev& s = devs[dev];
  o.mx = s.mx; o.my = s.my;
  o.jump = pressed(dev, JUMP); o.light = pressed(dev, LIGHT); o.heavy = pressed(dev, HEAVY);
  o.dodge = pressed(dev, DODGE); o.gb = pressed(dev, GB); o.guard = s.held[GUARD]; o.heavyHeld = s.held[HEAVY];
  o.downP = o.jump && s.my > 0.5f;
  return o;
}
}  // namespace In
#endif
