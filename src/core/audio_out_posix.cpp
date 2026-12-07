// Linux/Unix backend: stream raw PCM to the system player (pw-cat / paplay / aplay)
// through a pipe, so no audio library has to be linked.
#if !defined(_WIN32) && !defined(__ANDROID__)
#include <fcntl.h>
#include <unistd.h>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "audio_out.h"

namespace {
FILE* out = nullptr;

bool has(const char* cmd) {
  std::string c = std::string("command -v ") + cmd + " >/dev/null 2>&1";
  return std::system(c.c_str()) == 0;
}
}  // namespace

namespace AudioOut {
bool open(int rate) {
  std::string r = std::to_string(rate), cmd;
  if (has("pw-cat")) cmd = "pw-cat --playback --raw --rate " + r + " --channels 1 --format s16 --latency 25ms - 2>/dev/null";
  else if (has("paplay")) cmd = "paplay --raw --rate=" + r + " --channels=1 --format=s16le --latency-msec=25 2>/dev/null";
  else if (has("aplay")) cmd = "aplay -q -t raw -f S16_LE -r " + r + " -c 1 --buffer-time=40000 2>/dev/null";
  if (cmd.empty()) { std::fprintf(stderr, "[audio] no PCM player found; running silent\n"); return false; }
  std::signal(SIGPIPE, SIG_IGN);
  out = popen(cmd.c_str(), "w");
  if (!out) return false;
#ifdef F_SETPIPE_SZ
  fcntl(fileno(out), F_SETPIPE_SZ, 4096);  // keep latency low
#endif
  return true;
}

bool write(const int16_t* s, int n) {
  if (!out || std::fwrite(s, sizeof(int16_t), (size_t)n, out) != (size_t)n) return false;
  std::fflush(out);
  return true;
}

void close() {
  if (out) pclose(out);
  out = nullptr;
}
}  // namespace AudioOut
#endif
