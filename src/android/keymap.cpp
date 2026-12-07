#ifdef __ANDROID__
#include "keymap.h"
#include <android/keycodes.h>
#include "../core/bindings.h"
#include "../core/keys.h"

namespace Keymap {
int glfwKey(int k) {
  if (k >= AKEYCODE_A && k <= AKEYCODE_Z) return GLFW_KEY_A + (k - AKEYCODE_A);
  if (k >= AKEYCODE_0 && k <= AKEYCODE_9) return GLFW_KEY_0 + (k - AKEYCODE_0);
  if (k >= AKEYCODE_NUMPAD_0 && k <= AKEYCODE_NUMPAD_9) return GLFW_KEY_KP_0 + (k - AKEYCODE_NUMPAD_0);
  if (k >= AKEYCODE_F1 && k <= AKEYCODE_F12) return GLFW_KEY_F1 + (k - AKEYCODE_F1);
  switch (k) {
    case AKEYCODE_SPACE: return GLFW_KEY_SPACE;
    case AKEYCODE_ENTER: return GLFW_KEY_ENTER;
    case AKEYCODE_NUMPAD_ENTER: return GLFW_KEY_KP_ENTER;
    case AKEYCODE_DEL: return GLFW_KEY_BACKSPACE;
    case AKEYCODE_FORWARD_DEL: return GLFW_KEY_DELETE;
    case AKEYCODE_ESCAPE: return GLFW_KEY_ESCAPE;
    case AKEYCODE_BACK: return GLFW_KEY_ESCAPE;  // system back = Esc (back / pause)
    case AKEYCODE_TAB: return GLFW_KEY_TAB;
    case AKEYCODE_SHIFT_LEFT: return GLFW_KEY_LEFT_SHIFT;
    case AKEYCODE_SHIFT_RIGHT: return GLFW_KEY_RIGHT_SHIFT;
    case AKEYCODE_CTRL_LEFT: return GLFW_KEY_LEFT_CONTROL;
    case AKEYCODE_CTRL_RIGHT: return GLFW_KEY_RIGHT_CONTROL;
    case AKEYCODE_ALT_LEFT: return GLFW_KEY_LEFT_ALT;
    case AKEYCODE_ALT_RIGHT: return GLFW_KEY_RIGHT_ALT;
    case AKEYCODE_DPAD_UP: return GLFW_KEY_UP;
    case AKEYCODE_DPAD_DOWN: return GLFW_KEY_DOWN;
    case AKEYCODE_DPAD_LEFT: return GLFW_KEY_LEFT;
    case AKEYCODE_DPAD_RIGHT: return GLFW_KEY_RIGHT;
    case AKEYCODE_DPAD_CENTER: return GLFW_KEY_ENTER;
    case AKEYCODE_INSERT: return GLFW_KEY_INSERT;
    case AKEYCODE_MOVE_HOME: return GLFW_KEY_HOME;
    case AKEYCODE_MOVE_END: return GLFW_KEY_END;
    case AKEYCODE_PAGE_UP: return GLFW_KEY_PAGE_UP;
    case AKEYCODE_PAGE_DOWN: return GLFW_KEY_PAGE_DOWN;
    case AKEYCODE_CAPS_LOCK: return GLFW_KEY_CAPS_LOCK;
    case AKEYCODE_NUMPAD_ADD: return GLFW_KEY_KP_ADD;
    case AKEYCODE_NUMPAD_SUBTRACT: return GLFW_KEY_KP_SUBTRACT;
    case AKEYCODE_NUMPAD_MULTIPLY: return GLFW_KEY_KP_MULTIPLY;
    case AKEYCODE_NUMPAD_DIVIDE: return GLFW_KEY_KP_DIVIDE;
    case AKEYCODE_NUMPAD_DOT: return GLFW_KEY_KP_DECIMAL;
    case AKEYCODE_COMMA: return GLFW_KEY_COMMA;
    case AKEYCODE_PERIOD: return GLFW_KEY_PERIOD;
    case AKEYCODE_SLASH: return GLFW_KEY_SLASH;
    case AKEYCODE_MINUS: return GLFW_KEY_MINUS;
    case AKEYCODE_EQUALS: return GLFW_KEY_EQUAL;
    case AKEYCODE_APOSTROPHE: return GLFW_KEY_APOSTROPHE;
    case AKEYCODE_SEMICOLON: return GLFW_KEY_SEMICOLON;
    case AKEYCODE_LEFT_BRACKET: return GLFW_KEY_LEFT_BRACKET;
    case AKEYCODE_RIGHT_BRACKET: return GLFW_KEY_RIGHT_BRACKET;
    case AKEYCODE_BACKSLASH: return GLFW_KEY_BACKSLASH;
    case AKEYCODE_GRAVE: return GLFW_KEY_GRAVE_ACCENT;
    default: return -1;
  }
}

int padButton(int k) {
  switch (k) {
    case AKEYCODE_BUTTON_A: return GLFW_GAMEPAD_BUTTON_A;
    case AKEYCODE_BUTTON_B: return GLFW_GAMEPAD_BUTTON_B;
    case AKEYCODE_BUTTON_X: return GLFW_GAMEPAD_BUTTON_X;
    case AKEYCODE_BUTTON_Y: return GLFW_GAMEPAD_BUTTON_Y;
    case AKEYCODE_BUTTON_L1: return GLFW_GAMEPAD_BUTTON_LEFT_BUMPER;
    case AKEYCODE_BUTTON_R1: return GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER;
    case AKEYCODE_BUTTON_SELECT: return GLFW_GAMEPAD_BUTTON_BACK;
    case AKEYCODE_BACK: return GLFW_GAMEPAD_BUTTON_BACK;  // some pads send this for select
    case AKEYCODE_BUTTON_START: return GLFW_GAMEPAD_BUTTON_START;
    case AKEYCODE_MENU: return GLFW_GAMEPAD_BUTTON_START;
    case AKEYCODE_BUTTON_MODE: return GLFW_GAMEPAD_BUTTON_GUIDE;
    case AKEYCODE_BUTTON_THUMBL: return GLFW_GAMEPAD_BUTTON_LEFT_THUMB;
    case AKEYCODE_BUTTON_THUMBR: return GLFW_GAMEPAD_BUTTON_RIGHT_THUMB;
    case AKEYCODE_DPAD_UP: return GLFW_GAMEPAD_BUTTON_DPAD_UP;
    case AKEYCODE_DPAD_RIGHT: return GLFW_GAMEPAD_BUTTON_DPAD_RIGHT;
    case AKEYCODE_DPAD_DOWN: return GLFW_GAMEPAD_BUTTON_DPAD_DOWN;
    case AKEYCODE_DPAD_LEFT: return GLFW_GAMEPAD_BUTTON_DPAD_LEFT;
    case AKEYCODE_DPAD_CENTER: return GLFW_GAMEPAD_BUTTON_A;
    case AKEYCODE_BUTTON_L2: return Bind::PAD_LT;
    case AKEYCODE_BUTTON_R2: return Bind::PAD_RT;
    default: return -1;
  }
}

char typed(int k, bool shift) {
  if (k >= AKEYCODE_A && k <= AKEYCODE_Z) return (char)((shift ? 'A' : 'a') + (k - AKEYCODE_A));
  if (k >= AKEYCODE_0 && k <= AKEYCODE_9 && !shift) return (char)('0' + (k - AKEYCODE_0));
  if (k >= AKEYCODE_NUMPAD_0 && k <= AKEYCODE_NUMPAD_9) return (char)('0' + (k - AKEYCODE_NUMPAD_0));
  switch (k) {
    case AKEYCODE_SPACE: return ' ';
    case AKEYCODE_PERIOD: return shift ? '>' : '.';
    case AKEYCODE_NUMPAD_DOT: return '.';
    case AKEYCODE_COMMA: return shift ? '<' : ',';
    case AKEYCODE_MINUS: return shift ? '_' : '-';
    case AKEYCODE_SEMICOLON: return shift ? ':' : ';';
    case AKEYCODE_SLASH: return shift ? '?' : '/';
    default: return 0;
  }
}
}  // namespace Keymap
#endif
