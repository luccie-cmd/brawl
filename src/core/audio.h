// Procedural sound effects. A software synth renders 16-bit PCM and streams it
// to the system's PCM player (pw-cat / paplay / aplay) through a pipe, so no
// audio library is linked. If no player exists the game simply runs silent.
#pragma once

namespace Audio {
void init();
void shutdown();
bool enabled();

void ui();
void confirm();
void back();
void jump();
void land();
void dodge();
void swing(bool heavy);
void indicator();
void hit(float power);
void clang(bool heavy);
void parry();
void gb();
void ko();
void count(bool final);
void exhaust();
}  // namespace Audio
