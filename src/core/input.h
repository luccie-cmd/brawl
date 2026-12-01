// Unified input: two keyboard layouts + up to four gamepads (GLFW standard mapping).
// Device ids: 0 = keyboard WASD, 1 = keyboard arrows/numpad, 2..5 = gamepads 1..4.
#pragma once
#include <string>
#include <vector>
#include "../game/types.h"

struct GLFWwindow;

namespace In {
enum Btn { JUMP, LIGHT, HEAVY, DODGE, GB, GUARD, START, CONFIRM, BACK, L, R, U, D, NB };
constexpr int NDEV = 6;

void init(GLFWwindow* w);   // also loads saved key bindings
void keyEvent(int key, int action);  // forward from the GLFW key callback
void textEvent(unsigned codepoint);  // forward from the GLFW char callback (and paste)
void poll();
int capturedKey();          // key pressed since the last poll, or -1 (for rebinding)
int capturedPad();          // gamepad code newly pressed on any pad, or -1
std::string typedText();    // printable ASCII typed since the last poll
bool ctrlHeld();
void setClipboard(const std::string& s);
bool held(int dev, int b);
bool pressed(int dev, int b);
bool nav(int dev, int b);  // pressed, or held with key-repeat
std::vector<int> active();
int anyPressed(int b);     // device id or -1
int anyNav(int b);
int padCount();
std::string label(int dev);
const char* confirmHint(int dev);
Intent intent(int dev);
}  // namespace In
