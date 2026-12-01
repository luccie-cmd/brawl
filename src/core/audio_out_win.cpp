// Windows backend: waveOut (winmm, part of Windows) with a small ring of buffers.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <cstring>
#include "audio_out.h"

namespace {
constexpr int NBUF = 6;
constexpr int MAXN = 512;
HWAVEOUT dev = nullptr;
HANDLE evt = nullptr;
WAVEHDR hdr[NBUF];
int16_t data[NBUF][MAXN];
int next = 0;
}  // namespace

namespace AudioOut {
bool open(int rate) {
  WAVEFORMATEX fmt{};
  fmt.wFormatTag = WAVE_FORMAT_PCM;
  fmt.nChannels = 1;
  fmt.nSamplesPerSec = (DWORD)rate;
  fmt.wBitsPerSample = 16;
  fmt.nBlockAlign = 2;
  fmt.nAvgBytesPerSec = (DWORD)rate * 2;
  evt = CreateEventA(nullptr, FALSE, FALSE, nullptr);
  if (waveOutOpen(&dev, WAVE_MAPPER, &fmt, (DWORD_PTR)evt, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
    dev = nullptr;
    return false;
  }
  for (int i = 0; i < NBUF; i++) {
    std::memset(&hdr[i], 0, sizeof(WAVEHDR));
    hdr[i].dwFlags = WHDR_DONE;  // mark as free
  }
  return true;
}

bool write(const int16_t* s, int n) {
  if (!dev) return false;
  if (n > MAXN) n = MAXN;
  WAVEHDR& h = hdr[next];
  while (!(h.dwFlags & WHDR_DONE)) WaitForSingleObject(evt, 50);  // wait for a free buffer
  if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(dev, &h, sizeof(WAVEHDR));
  std::memcpy(data[next], s, (size_t)n * sizeof(int16_t));
  h.lpData = (LPSTR)data[next];
  h.dwBufferLength = (DWORD)(n * sizeof(int16_t));
  h.dwFlags = 0;
  if (waveOutPrepareHeader(dev, &h, sizeof(WAVEHDR)) != MMSYSERR_NOERROR) return false;
  if (waveOutWrite(dev, &h, sizeof(WAVEHDR)) != MMSYSERR_NOERROR) return false;
  next = (next + 1) % NBUF;
  return true;
}

void close() {
  if (!dev) return;
  waveOutReset(dev);
  for (auto& h : hdr) if (h.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(dev, &h, sizeof(WAVEHDR));
  waveOutClose(dev);
  dev = nullptr;
  if (evt) CloseHandle(evt);
  evt = nullptr;
}
}  // namespace AudioOut
#endif
