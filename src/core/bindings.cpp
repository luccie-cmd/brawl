#include "bindings.h"
#include "keys.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "input.h"

namespace {
std::vector<int> table[Bind::NPROF][In::NB];

const std::vector<Bind::Action> KB_ACTIONS = {
    {In::L, "MOVE LEFT", "left"}, {In::R, "MOVE RIGHT", "right"},
    {In::U, "AIM / GUARD HIGH", "up"}, {In::D, "AIM / GUARD LOW", "down"},
    {In::JUMP, "JUMP", "jump"}, {In::LIGHT, "LIGHT ATTACK", "light"}, {In::HEAVY, "HEAVY / PARRY", "heavy"},
    {In::DODGE, "DODGE / FEINT", "dodge"}, {In::GB, "GRAPPLE", "gb"}, {In::GUARD, "GUARD (HOLD)", "guard"},
};
const std::vector<Bind::Action> PAD_ACTIONS = {
    {In::JUMP, "JUMP", "jump"}, {In::LIGHT, "LIGHT ATTACK", "light"}, {In::HEAVY, "HEAVY / PARRY", "heavy"},
    {In::DODGE, "DODGE / FEINT", "dodge"}, {In::GB, "GRAPPLE", "gb"}, {In::GUARD, "GUARD (HOLD)", "guard"},
    {In::START, "PAUSE", "pause"},
};

void defaults(int p) {
  for (auto& v : table[p]) v.clear();
  auto& t = table[p];
  if (p == Bind::KB1) {
    t[In::L] = {GLFW_KEY_A}; t[In::R] = {GLFW_KEY_D}; t[In::U] = {GLFW_KEY_W}; t[In::D] = {GLFW_KEY_S};
    t[In::JUMP] = {GLFW_KEY_SPACE}; t[In::LIGHT] = {GLFW_KEY_J}; t[In::HEAVY] = {GLFW_KEY_K};
    t[In::DODGE] = {GLFW_KEY_L}; t[In::GB] = {GLFW_KEY_I, GLFW_KEY_H}; t[In::GUARD] = {GLFW_KEY_LEFT_SHIFT};
  } else if (p == Bind::KB2) {
    t[In::L] = {GLFW_KEY_LEFT}; t[In::R] = {GLFW_KEY_RIGHT}; t[In::U] = {GLFW_KEY_UP}; t[In::D] = {GLFW_KEY_DOWN};
    t[In::JUMP] = {GLFW_KEY_KP_0}; t[In::LIGHT] = {GLFW_KEY_KP_1}; t[In::HEAVY] = {GLFW_KEY_KP_2};
    t[In::DODGE] = {GLFW_KEY_KP_3}; t[In::GB] = {GLFW_KEY_KP_5}; t[In::GUARD] = {GLFW_KEY_RIGHT_SHIFT, GLFW_KEY_KP_4};
  } else {
    t[In::JUMP] = {GLFW_GAMEPAD_BUTTON_A}; t[In::LIGHT] = {GLFW_GAMEPAD_BUTTON_X};
    t[In::HEAVY] = {GLFW_GAMEPAD_BUTTON_Y}; t[In::DODGE] = {GLFW_GAMEPAD_BUTTON_B};
    t[In::GB] = {GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER, Bind::PAD_RT};
    t[In::GUARD] = {GLFW_GAMEPAD_BUTTON_LEFT_BUMPER, Bind::PAD_LT};
    t[In::START] = {GLFW_GAMEPAD_BUTTON_START};
  }
}

std::string keyName(int k) {
  if ((k >= GLFW_KEY_A && k <= GLFW_KEY_Z) || (k >= GLFW_KEY_0 && k <= GLFW_KEY_9)) {
#ifndef __ANDROID__
    const char* n = glfwGetKeyName(k, 0);  // layout-aware (AZERTY etc.)
    if (n && n[0] && !n[1] && std::isalnum((unsigned char)n[0])) return std::string(1, (char)std::toupper(n[0]));
#endif
    return std::string(1, (char)k);
  }
  if (k >= GLFW_KEY_KP_0 && k <= GLFW_KEY_KP_9) return "NUM " + std::to_string(k - GLFW_KEY_KP_0);
  if (k >= GLFW_KEY_F1 && k <= GLFW_KEY_F25) return "F" + std::to_string(k - GLFW_KEY_F1 + 1);
  switch (k) {
    case GLFW_KEY_SPACE: return "SPACE";
    case GLFW_KEY_ENTER: return "ENTER";
    case GLFW_KEY_TAB: return "TAB";
    case GLFW_KEY_BACKSPACE: return "BACKSPACE";
    case GLFW_KEY_LEFT_SHIFT: return "L-SHIFT";
    case GLFW_KEY_RIGHT_SHIFT: return "R-SHIFT";
    case GLFW_KEY_LEFT_CONTROL: return "L-CTRL";
    case GLFW_KEY_RIGHT_CONTROL: return "R-CTRL";
    case GLFW_KEY_LEFT_ALT: return "L-ALT";
    case GLFW_KEY_RIGHT_ALT: return "R-ALT";
    case GLFW_KEY_LEFT: return "LEFT";
    case GLFW_KEY_RIGHT: return "RIGHT";
    case GLFW_KEY_UP: return "UP";
    case GLFW_KEY_DOWN: return "DOWN";
    case GLFW_KEY_INSERT: return "INSERT";
    case GLFW_KEY_DELETE: return "DELETE";
    case GLFW_KEY_HOME: return "HOME";
    case GLFW_KEY_END: return "END";
    case GLFW_KEY_PAGE_UP: return "PG UP";
    case GLFW_KEY_PAGE_DOWN: return "PG DOWN";
    case GLFW_KEY_CAPS_LOCK: return "CAPS";
    case GLFW_KEY_KP_ADD: return "NUM +";
    case GLFW_KEY_KP_SUBTRACT: return "NUM -";
    case GLFW_KEY_KP_MULTIPLY: return "NUM MUL";
    case GLFW_KEY_KP_DIVIDE: return "NUM /";
    case GLFW_KEY_KP_DECIMAL: return "NUM .";
    case GLFW_KEY_KP_ENTER: return "NUM ENTER";
    case GLFW_KEY_COMMA: return ",";
    case GLFW_KEY_PERIOD: return ".";
    case GLFW_KEY_SLASH: return "/";
    case GLFW_KEY_MINUS: return "-";
    case GLFW_KEY_EQUAL: return "=";
    case GLFW_KEY_APOSTROPHE: return "'";
    case GLFW_KEY_SEMICOLON: return "SEMICOLON";
    case GLFW_KEY_LEFT_BRACKET: return "L-BRACKET";
    case GLFW_KEY_RIGHT_BRACKET: return "R-BRACKET";
    case GLFW_KEY_BACKSLASH: return "BACKSLASH";
    case GLFW_KEY_GRAVE_ACCENT: return "GRAVE";
    default: return "KEY " + std::to_string(k);
  }
}

std::string padName(int c) {
  static const char* N[Bind::PAD_CODES] = {"A", "B", "X", "Y", "LB", "RB", "BACK", "START", "GUIDE", "L-STICK",
                                           "R-STICK", "D-UP", "D-RIGHT", "D-DOWN", "D-LEFT", "LT", "RT"};
  return c >= 0 && c < Bind::PAD_CODES ? N[c] : "?";
}
}  // namespace

namespace Bind {
const std::vector<Action>& actions(int p) { return p == PAD ? PAD_ACTIONS : KB_ACTIONS; }
const std::vector<int>& get(int p, int btn) { return table[p][btn]; }

void set(int p, int btn, int code) {
  std::vector<int> old = table[p][btn];
  for (const Action& a : actions(p)) {
    if (a.btn == btn) continue;
    auto& v = table[p][a.btn];
    auto it = std::find(v.begin(), v.end(), code);
    if (it == v.end()) continue;
    // Swap: the other action inherits this action's previous primary binding.
    if (!old.empty() && std::find(v.begin(), v.end(), old[0]) == v.end()) *it = old[0];
    else v.erase(it);
  }
  table[p][btn] = {code};
}

void resetDefaults(int p) { defaults(p); }
std::string codeName(int p, int code) { return p == PAD ? padName(code) : keyName(code); }

std::string names(int p, int btn) {
  const auto& v = table[p][btn];
  if (v.empty()) return "-";
  std::string s;
  for (size_t i = 0; i < v.size(); i++) s += (i ? " / " : "") + codeName(p, v[i]);
  return s;
}

bool reservedKey(int k) { return k == GLFW_KEY_ESCAPE || k == GLFW_KEY_F11 || k == GLFW_KEY_ENTER; }

std::string path() {
#ifdef _WIN32
  const char* base = std::getenv("APPDATA");
  std::string dir = base ? std::string(base) + "\\Ironvow" : "Ironvow";
  return dir + "\\controls.cfg";
#else
  const char* xdg = std::getenv("XDG_CONFIG_HOME");
  const char* home = std::getenv("HOME");
  std::string dir = xdg && *xdg ? std::string(xdg) + "/ironvow" : std::string(home ? home : ".") + "/.config/ironvow";
  return dir + "/controls.cfg";
#endif
}

void load() {
  for (int p = 0; p < NPROF; p++) defaults(p);
  std::ifstream in(path());
  std::vector<int> saved[NPROF];  // actions the file sets
  std::string line;
  const char* pname[NPROF] = {"kb1", "kb2", "pad"};
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream ss(line);
    std::string prof, act;
    ss >> prof >> act;
    if (act == "throw") act = "gb";  // files saved by older versions
    for (int p = 0; p < NPROF; p++) {
      if (prof != pname[p]) continue;
      for (const Action& a : actions(p)) {
        if (act != a.id) continue;
        std::vector<int> codes;
        int c;
        while (ss >> c) if (c >= 0 && (p != PAD || c < PAD_CODES)) codes.push_back(c);
        table[p][a.btn] = codes;
        saved[p].push_back(a.btn);
      }
    }
  }
  // Actions the file doesn't know yet keep only default keys that are still free.
  for (int p = 0; p < NPROF; p++) {
    for (const Action& a : actions(p)) {
      if (std::find(saved[p].begin(), saved[p].end(), a.btn) != saved[p].end()) continue;
      auto& v = table[p][a.btn];
      for (int b : saved[p])
        for (int c : table[p][b]) v.erase(std::remove(v.begin(), v.end(), c), v.end());
    }
  }
}

void save() {
  std::error_code ec;
  std::filesystem::create_directories(std::filesystem::path(path()).parent_path(), ec);
  std::ofstream out(path());
  if (!out) return;
  const char* pname[NPROF] = {"kb1", "kb2", "pad"};
  out << "# Ironvow controls: <profile> <action> <codes...>  (GLFW key / gamepad codes)\n";
  for (int p = 0; p < NPROF; p++) {
    for (const Action& a : actions(p)) {
      out << pname[p] << ' ' << a.id;
      for (int c : table[p][a.btn]) out << ' ' << c;
      out << '\n';
    }
  }
}
}  // namespace Bind
