// Android key codes -> the GLFW key / gamepad codes the game stores its bindings in.
#pragma once

namespace Keymap {
int glfwKey(int akeycode);           // keyboard key, or -1 if the game has no use for it
int padButton(int akeycode);         // GLFW gamepad button (or Bind::PAD_LT / PAD_RT), or -1
char typed(int akeycode, bool shift);  // printable ASCII the key types, or 0
}  // namespace Keymap
