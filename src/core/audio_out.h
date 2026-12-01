// Platform PCM output used by the synth: 44.1 kHz mono signed 16-bit.
// write() blocks until the device can take more data, which paces the mixer.
#pragma once
#include <cstdint>

namespace AudioOut {
bool open(int rate);
bool write(const int16_t* samples, int n);
void close();
}  // namespace AudioOut
