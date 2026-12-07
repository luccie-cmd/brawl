// Small platform services the menus need beyond input: whether the device is a
// touch screen, and a native text box (Android pops up a dialog with the soft
// keyboard; desktop types straight into the menu, so these do nothing there).
#pragma once
#include <string>

namespace Platform {
enum TextKind { ROOM_CODE, ADDRESS };

bool touch();                                                     // phone / tablet build
void askText(TextKind kind, const std::string& title, const std::string& initial);
int textReply(std::string& out);  // 1 = entered (out = text), -1 = cancelled, 0 = nothing yet
}  // namespace Platform
