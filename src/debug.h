// Command-line options for demos and automated screenshots.
#pragma once
#include <string>

struct Options {
  bool demo = false;      // --demo        : jump straight into a CPU vs CPU match
  int stage = 0;          // --stage N     : stage for --demo
  std::string scene;      // --scene NAME  : title|mode|help|select|stage|fight
  int ticks = 0;          // --ticks N     : fast-forward N updates before the first frame
  std::string shot;       // --shot FILE   : write the first frame to FILE (PPM) and exit
  bool fullscreen = false;
};

Options parseOptions(int argc, char** argv);
void saveScreenshot(const std::string& path, int w, int h);
