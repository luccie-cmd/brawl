#include "platform.h"

#ifndef __ANDROID__
namespace Platform {
bool touch() { return false; }
void askText(TextKind, const std::string&, const std::string&) {}
int textReply(std::string&) { return 0; }
}  // namespace Platform
#endif
