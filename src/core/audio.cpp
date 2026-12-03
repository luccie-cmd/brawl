#include "audio.h"
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <vector>
#include "audio_out.h"

namespace {
constexpr int RATE = 44100;
constexpr int BLOCK = 256;
constexpr float TWO_PI = 6.28318530718f;
enum Wave { SINE, TRI, SQUARE, SAW, NOISE };
enum Filt { BP, LP, HP };

struct Voice {
  Wave wave = SINE; Filt filt = BP;
  float f0 = 440, f1 = 0, dur = 0.1f, vol = 0.2f, q = 1, t = 0;
  double ph = 0;
  float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  uint32_t rng = 22222;
};

std::vector<Voice> voices, pending;
std::mutex mtx;
std::thread worker;
std::atomic<bool> running{false};
bool opened = false;

// Matches the old WebAudio envelope: 5 ms exponential attack, exponential decay to silence.
float envelope(const Voice& v) {
  const float lo = 0.0001f, att = 0.005f;
  if (v.t >= v.dur) return 0;
  if (v.t < att) return lo * std::pow(v.vol / lo, v.t / att);
  return v.vol * std::pow(lo / v.vol, (v.t - att) / (v.dur - att));
}
float freqAt(const Voice& v) {
  if (v.f1 <= 0) return v.f0;
  return v.f0 * std::pow(v.f1 / v.f0, std::fmin(1.f, v.t / v.dur));
}
// RBJ biquad cookbook coefficients.
void coeffs(Voice& v, float f) {
  f = std::fmin(std::fmax(f, 20.f), RATE * 0.45f);
  float w0 = TWO_PI * f / RATE, cs = std::cos(w0), al = std::sin(w0) / (2 * std::fmax(v.q, 0.05f));
  float b0, b1, b2, a0 = 1 + al;
  if (v.filt == LP) { b0 = (1 - cs) / 2; b1 = 1 - cs; b2 = b0; }
  else if (v.filt == HP) { b0 = (1 + cs) / 2; b1 = -(1 + cs); b2 = b0; }
  else { b0 = al; b1 = 0; b2 = -al; }
  v.b0 = b0 / a0; v.b1 = b1 / a0; v.b2 = b2 / a0; v.a1 = -2 * cs / a0; v.a2 = (1 - al) / a0;
}

float sample(Voice& v) {
  float f = freqAt(v);
  if (v.wave == NOISE) {
    v.rng ^= v.rng << 13; v.rng ^= v.rng >> 17; v.rng ^= v.rng << 5;
    float x = (v.rng % 20001) / 10000.f - 1.f;
    float y = v.b0 * x + v.b1 * v.x1 + v.b2 * v.x2 - v.a1 * v.y1 - v.a2 * v.y2;
    v.x2 = v.x1; v.x1 = x; v.y2 = v.y1; v.y1 = y;
    return y;
  }
  v.ph += f / RATE;
  v.ph -= std::floor(v.ph);
  float p = (float)v.ph;
  switch (v.wave) {
    case TRI: return 4 * std::fabs(p - 0.5f) - 1;
    case SQUARE: return p < 0.5f ? 0.6f : -0.6f;
    case SAW: return (2 * p - 1) * 0.6f;
    default: return std::sin(TWO_PI * p);
  }
}

void render(float* buf, int n) {
  std::lock_guard<std::mutex> lk(mtx);
  voices.insert(voices.end(), pending.begin(), pending.end());
  pending.clear();
  const float dt = 1.f / RATE;
  for (Voice& v : voices) {
    for (int i = 0; i < n; i++) {
      if (v.t < 0) { v.t += dt; continue; }
      if (v.wave == NOISE && (i & 15) == 0) coeffs(v, freqAt(v));
      buf[i] += sample(v) * envelope(v);
      v.t += dt;
    }
  }
  std::vector<Voice> keep;
  for (Voice& v : voices) if (v.t < v.dur + 0.02f) keep.push_back(v);
  voices.swap(keep);
}

void loop() {
  float f[BLOCK];
  int16_t s[BLOCK];
  while (running) {
    for (float& x : f) x = 0;
    render(f, BLOCK);
    for (int i = 0; i < BLOCK; i++) s[i] = (int16_t)(std::tanh(f[i] * 0.55f * 1.4f) * 30000.f);
    if (!AudioOut::write(s, BLOCK)) break;  // blocks = real-time pacing
  }
}

void push(Voice v, float delay) {
  if (!running) return;
  v.t = -delay;
  v.rng = (uint32_t)(std::rand() | 1);
  if (v.wave == NOISE) coeffs(v, v.f0);
  std::lock_guard<std::mutex> lk(mtx);
  if (pending.size() + voices.size() < 64) pending.push_back(v);
}
void tone(float freq, float dur, float vol, Wave w = SINE, float slide = 0, float delay = 0) {
  Voice v; v.wave = w; v.f0 = freq; v.f1 = slide; v.dur = dur; v.vol = vol;
  push(v, delay);
}
void noise(float dur, float freq, float q, float vol, Filt flt = BP, float slide = 0, float delay = 0) {
  Voice v; v.wave = NOISE; v.filt = flt; v.f0 = freq; v.f1 = slide; v.q = q; v.dur = dur; v.vol = vol * 1.6f;
  push(v, delay);
}
}  // namespace

namespace Audio {
void init() {
  if (!AudioOut::open(RATE)) return;
  opened = true;
  running = true;
  worker = std::thread(loop);
}
void shutdown() {
  if (!opened) return;
  running = false;
  if (worker.joinable()) worker.join();
  AudioOut::close();
  opened = false;
}
bool enabled() { return running; }

void ui() { tone(520, 0.07f, 0.14f, TRI); }
void confirm() { tone(660, 0.09f, 0.2f, TRI); tone(990, 0.16f, 0.18f, TRI, 0, 0.07f); }
void back() { tone(440, 0.12f, 0.15f, TRI, 280); }
void jump() { noise(0.12f, 900, 0.7f, 0.16f, BP, 2200); }
void land() { noise(0.1f, 420, 0.6f, 0.22f, LP, 120); }
void dodge() { noise(0.22f, 600, 0.8f, 0.24f, BP, 2600); }
void swing(bool h) { noise(h ? 0.3f : 0.17f, h ? 500 : 1100, 1.4f, h ? 0.45f : 0.3f, BP, h ? 2600 : 3800); }
void hit(float p) {
  float v = std::fmin(1.f, 0.35f + p * 0.03f);
  tone(140, 0.22f, v * 0.7f, SINE, 45);
  noise(0.18f, 1200, 0.6f, v * 0.6f, LP, 300);
  if (p > 14) noise(0.4f, 300, 0.5f, v * 0.5f, LP, 60);
}
void pickup() { tone(740, 0.08f, 0.18f, TRI); tone(1480, 0.2f, 0.16f, TRI, 0, 0.05f); noise(0.08f, 5000, 1.5f, 0.15f, HP); }
void clang(bool heavy) {
  const float fr[4] = {523, 1397, 2217, 3100};
  for (int i = 0; i < 4; i++) tone(fr[i] * (heavy ? 0.8f : 1), 0.35f - i * 0.05f, 0.1f, i % 2 ? SQUARE : TRI);
  noise(0.1f, 5000, 1.5f, 0.3f, HP);
}
void parry() { clang(true); tone(1568, 0.9f, 0.22f); tone(2349, 0.7f, 0.12f, SINE, 0, 0.03f); }
void gb() { noise(0.15f, 250, 1, 0.5f, LP, 80); tone(90, 0.2f, 0.4f, SQUARE, 50); }
void ko() { tone(70, 1.1f, 0.7f, SINE, 28); noise(1.0f, 800, 0.4f, 0.6f, LP, 60); tone(220, 0.6f, 0.15f, SAW, 55); }
void count(bool final) {
  tone(final ? 880 : 440, final ? 0.5f : 0.15f, 0.22f, SQUARE);
  if (final) tone(1320, 0.5f, 0.14f, SQUARE);
}
}  // namespace Audio
