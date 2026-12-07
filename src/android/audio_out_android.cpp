// Android backend: AAudio (API 26+), blocking writes so the synth thread is paced
// by the device exactly like the desktop backends.
#ifdef __ANDROID__
#include <aaudio/AAudio.h>
#include <android/log.h>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include "../core/audio_out.h"
#include "android_audio.h"

namespace {
std::mutex mtx;  // guards stream (audio thread writes, main thread pauses / closes)
AAudioStream* stream = nullptr;
int sampleRate = 44100;
std::atomic<bool> paused{false};

void closeStream() {
  if (!stream) return;
  AAudioStream_requestStop(stream);
  AAudioStream_close(stream);
  stream = nullptr;
}

bool openStream() {
  AAudioStreamBuilder* b = nullptr;
  if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return false;
  AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
  AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
  AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
  AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
  AAudioStreamBuilder_setChannelCount(b, 1);
  AAudioStreamBuilder_setSampleRate(b, sampleRate);
  aaudio_result_t r = AAudioStreamBuilder_openStream(b, &stream);
  AAudioStreamBuilder_delete(b);
  if (r != AAUDIO_OK || !stream) {
    __android_log_print(ANDROID_LOG_WARN, "ironvow", "AAudio open failed: %s", AAudio_convertResultToText(r));
    stream = nullptr;
    return false;
  }
  // Two bursts of headroom (at least ~23 ms) keeps latency low without underruns.
  int32_t burst = AAudioStream_getFramesPerBurst(stream);
  int32_t want = burst * 2 < 1024 ? 1024 : burst * 2;
  AAudioStream_setBufferSizeInFrames(stream, want);
  if (!paused) AAudioStream_requestStart(stream);
  return true;
}

void idle() { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
}  // namespace

namespace AudioOut {
bool open(int rate) {
  std::lock_guard<std::mutex> lk(mtx);
  sampleRate = rate;
  return openStream();
}

// Never gives up: a lost device (headphones unplugged, route change) is reopened, and
// while the app is paused samples are dropped at roughly real-time pace.
bool write(const int16_t* s, int n) {
  if (paused) { idle(); return true; }
  std::unique_lock<std::mutex> lk(mtx);
  if (!stream && !openStream()) { lk.unlock(); idle(); return true; }
  aaudio_result_t r = AAudioStream_write(stream, s, n, 200000000LL);  // 200 ms timeout
  if (r < 0) {
    closeStream();
    lk.unlock();
    idle();
  }
  return true;
}

void close() {
  std::lock_guard<std::mutex> lk(mtx);
  closeStream();
}
}  // namespace AudioOut

namespace AndroidAudio {
void setPaused(bool p) {
  if (paused == p) return;
  paused = p;
  std::lock_guard<std::mutex> lk(mtx);
  if (!stream) return;
  if (p) AAudioStream_requestPause(stream);
  else AAudioStream_requestStart(stream);
}
}  // namespace AndroidAudio
#endif
