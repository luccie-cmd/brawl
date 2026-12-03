#include "debug.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "gfx/gl.h"

Options parseOptions(int argc, char** argv) {
  Options o;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    if (a == "--demo") o.demo = true;
    else if (a == "--stage") o.stage = std::atoi(next().c_str());
    else if (a == "--scene") o.scene = next();
    else if (a == "--chars") { o.chars[0] = std::atoi(next().c_str()); o.chars[1] = std::atoi(next().c_str()); }
    else if (a == "--ticks") o.ticks = std::atoi(next().c_str());
    else if (a == "--shot") o.shot = next();
    else if (a == "--fullscreen") o.fullscreen = true;
    else if (a == "--shot-delay") o.shotDelay = std::atoi(next().c_str());
    else if (a == "--host") o.host = true;
    else if (a == "--shot-on-launch") o.shotOnLaunch = true;
    else if (a == "--join") o.join = next();
    else if (a == "--relay") {
      o.relayPort = 47821;
      if (i + 1 < argc && argv[i + 1][0] != '-') o.relayPort = std::atoi(argv[++i]);
    }
  }
  return o;
}

void saveScreenshot(const std::string& path, int w, int h) {
  std::vector<unsigned char> px((size_t)w * h * 3);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return;
  std::fprintf(f, "P6\n%d %d\n255\n", w, h);
  for (int y = h - 1; y >= 0; y--) std::fwrite(&px[(size_t)y * w * 3], 1, (size_t)w * 3, f);
  std::fclose(f);
}
