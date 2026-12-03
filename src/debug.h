// Command-line options for demos and automated screenshots.
#pragma once
#include <string>

struct Options {
  bool demo = false;      // --demo        : jump straight into a CPU vs CPU match
  int stage = 0;          // --stage N     : stage for --demo
  std::string scene;      // --scene NAME  : title|mode|help|select|stage|online|fight
  int ticks = 0;          // --ticks N     : fast-forward N updates before the first frame
  std::string shot;       // --shot FILE   : write a frame to FILE (PPM) and exit
  int shotDelay = 0;      // --shot-delay N: render N frames (real time) before the screenshot
  bool shotOnLaunch = false;  // --shot-on-launch: capture when someone is sent flying
  int chars[2] = {0, 1};  // --chars A B   : champions for --demo (0-based roster index)
  bool host = false;      // --host        : open an online lobby as host
  std::string join;       // --join ADDR   : join an online lobby
  bool fullscreen = false;
  std::string server;     // --server URL  : matchmaking server (ws:// or wss://)
};

Options parseOptions(int argc, char** argv);
void saveScreenshot(const std::string& path, int w, int h);
