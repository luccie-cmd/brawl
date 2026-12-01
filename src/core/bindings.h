// Rebindable controls: per-profile action -> key / gamepad-button lists, persisted
// to a small text file in the user's config directory.
#pragma once
#include <string>
#include <vector>

namespace Bind {
enum Profile { KB1 = 0, KB2 = 1, PAD = 2, NPROF = 3 };

// Virtual gamepad codes for the analog triggers (after GLFW's 0..14 buttons).
constexpr int PAD_LT = 15, PAD_RT = 16, PAD_CODES = 17;

struct Action { int btn; const char* label; const char* id; };

const std::vector<Action>& actions(int profile);  // rebindable actions, in display order
const std::vector<int>& get(int profile, int btn);
void set(int profile, int btn, int code);         // swaps with any action already using `code`
void resetDefaults(int profile);
std::string codeName(int profile, int code);
std::string names(int profile, int btn);          // e.g. "LB / LT"
bool reservedKey(int key);                        // keys that can't be bound (Esc, F11)

void load();
void save();
std::string path();
}  // namespace Bind
