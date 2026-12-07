// On-screen controls for touch screens. Menus get a d-pad plus A / B; fights get a
// floating stick on the left and the action buttons on the right. A finger keeps
// the button it started on held while it slides onto others, so guard + heavy
// (parry) works with one thumb.
#pragma once
#include <android/input.h>
#include "../core/input.h"

namespace Touch {
struct State {
  float mx = 0, my = 0;
  bool held[In::NB] = {};
};

void layout(float W, float H, float dp, bool fight);  // call once per frame before drawing
bool event(const AInputEvent* e);                     // touchscreen motion events
void read(State& out);  // current state; buttons tapped since the last read count as held
bool active();          // touch is the input in use (draw the controls)
void otherInput();      // a keyboard / gamepad was used: hide the controls
void draw();
}  // namespace Touch
