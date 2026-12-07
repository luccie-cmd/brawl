#ifdef __ANDROID__
#include "touch.h"
#include <cmath>
#include <initializer_list>
#include <vector>
#include "../gfx/draw.h"
#include "../gfx/font.h"

namespace {
struct Btn {
  float x = 0, y = 0, r = 0;
  const char* label = "";
  int b1 = -1, b2 = -1;  // In:: buttons it holds
  Col col;
};
struct Finger {
  int id = -1;
  int origin = -1;  // button index it started on, -1 = stick
  int over = -1;    // button index it is over now
  float x = 0, y = 0;
};

std::vector<Btn> btns;
std::vector<Finger> fingers;
bool fightMode = false, shown = true;
float viewW = 1, viewH = 1, unit = 1;
// Floating stick: origin where the finger landed.
int stickId = -1;
float sx = 0, sy = 0, sdx = 0, sdy = 0, stickR = 60, ghostX = 0, ghostY = 0;
bool latched[In::NB] = {};

int hit(float x, float y) {
  int best = -1;
  float bd = 1e9f;
  for (size_t i = 0; i < btns.size(); i++) {
    float d = std::hypot(x - btns[i].x, y - btns[i].y);
    if (d < btns[i].r * 1.3f && d < bd) { bd = d; best = (int)i; }
  }
  return best;
}

void press(int idx) {
  if (idx < 0 || idx >= (int)btns.size()) return;
  if (btns[idx].b1 >= 0) latched[btns[idx].b1] = true;
  if (btns[idx].b2 >= 0) latched[btns[idx].b2] = true;
}

Finger* find(int id) {
  for (Finger& f : fingers) if (f.id == id) return &f;
  return nullptr;
}

void down(int id, float x, float y) {
  shown = true;
  int b = hit(x, y);
  if (b < 0 && !(fightMode && x < viewW * 0.45f && stickId < 0)) return;  // empty screen
  Finger f;
  f.id = id; f.origin = b; f.over = b; f.x = x; f.y = y;
  fingers.push_back(f);
  if (b >= 0) press(b);
  else { stickId = id; sx = x; sy = y; sdx = sdy = 0; }
}

void move(int id, float x, float y) {
  Finger* f = find(id);
  if (!f) return;
  f->x = x; f->y = y;
  if (id == stickId) { sdx = x - sx; sdy = y - sy; return; }
  int b = hit(x, y);
  if (b != f->over && b >= 0 && b != f->origin) press(b);
  f->over = b;
}

void up(int id) {
  if (id == stickId) { stickId = -1; sdx = sdy = 0; }
  for (size_t i = 0; i < fingers.size(); i++)
    if (fingers[i].id == id) { fingers.erase(fingers.begin() + i); return; }
}

void addBtn(float x, float y, float r, const char* label, int b1, int b2, Col c) {
  Btn b; b.x = x; b.y = y; b.r = r; b.label = label; b.b1 = b1; b.b2 = b2; b.col = c;
  btns.push_back(b);
}
}  // namespace

namespace Touch {
void layout(float W, float H, float dp, bool fight) {
  if (fight != fightMode) {  // switching between menus and fights drops every finger
    fingers.clear(); stickId = -1; sdx = sdy = 0;
    for (bool& l : latched) l = false;
  }
  fightMode = fight; viewW = W; viewH = H; unit = dp;
  btns.clear();
  // Right-hand diamond, like a gamepad's face buttons.
  float r = 34 * dp, d = 76 * dp, cx = W - 64 * dp - d, cy = H - 52 * dp - d;
  const Col cA = hex(0x6fd08c), cB = hex(0xe8675f), cX = hex(0x6aa8f0), cY = hex(0xf1c46a), cS = hex(0xc9b8a0);
  if (fight) {
    addBtn(cx, cy + d, r, "JUMP", In::JUMP, In::CONFIRM, cA);
    addBtn(cx + d, cy, r, "DODGE", In::DODGE, In::BACK, cB);
    addBtn(cx - d, cy, r, "LIGHT", In::LIGHT, -1, cX);
    addBtn(cx, cy - d, r, "HEAVY", In::HEAVY, -1, cY);
    addBtn(cx - d, cy - d, r * 0.9f, "GUARD", In::GUARD, -1, cS);
    addBtn(cx + d, cy - d, r * 0.9f, "GRAB", In::GB, -1, cS);
    addBtn(W / 2, 34 * dp, 24 * dp, "II", In::START, -1, cS);  // top centre, clear of the HUD
    stickR = 58 * dp;
    ghostX = 40 * dp + stickR * 1.6f; ghostY = H - 40 * dp - stickR * 1.6f;
  } else {
    float px = 40 * dp + d, py = H - 40 * dp - d, pr = 32 * dp;
    addBtn(px, py - d * 0.85f, pr, "", In::U, -1, cS);
    addBtn(px, py + d * 0.85f, pr, "", In::D, -1, cS);
    addBtn(px - d * 0.85f, py, pr, "", In::L, -1, cS);
    addBtn(px + d * 0.85f, py, pr, "", In::R, -1, cS);
    addBtn(cx, cy + d * 0.5f, r * 1.1f, "A", In::CONFIRM, -1, cA);
    addBtn(cx + d, cy - d * 0.3f, r * 1.1f, "B", In::BACK, -1, cB);
  }
}

bool event(const AInputEvent* e) {
  if (AInputEvent_getType(e) != AINPUT_EVENT_TYPE_MOTION) return false;
  if (!(AInputEvent_getSource(e) & AINPUT_SOURCE_CLASS_POINTER)) return false;  // finger, mouse or pen
  int32_t a = AMotionEvent_getAction(e);
  int act = a & AMOTION_EVENT_ACTION_MASK;
  size_t idx = (size_t)((a & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
  auto pid = [&](size_t i) { return (int)AMotionEvent_getPointerId(e, i); };
  switch (act) {
    case AMOTION_EVENT_ACTION_DOWN:
    case AMOTION_EVENT_ACTION_POINTER_DOWN:
      down(pid(idx), AMotionEvent_getX(e, idx), AMotionEvent_getY(e, idx));
      break;
    case AMOTION_EVENT_ACTION_MOVE:
      for (size_t i = 0; i < AMotionEvent_getPointerCount(e); i++) move(pid(i), AMotionEvent_getX(e, i), AMotionEvent_getY(e, i));
      break;
    case AMOTION_EVENT_ACTION_UP:
    case AMOTION_EVENT_ACTION_POINTER_UP:
      up(pid(idx));
      break;
    case AMOTION_EVENT_ACTION_CANCEL:
      fingers.clear(); stickId = -1; sdx = sdy = 0;
      break;
    default: break;
  }
  return true;
}

void read(State& s) {
  s = State();
  for (int b = 0; b < In::NB; b++) s.held[b] = latched[b];
  for (const Finger& f : fingers) {
    for (int i : {f.origin, f.over}) {
      if (i < 0 || i >= (int)btns.size()) continue;
      if (btns[i].b1 >= 0) s.held[btns[i].b1] = true;
      if (btns[i].b2 >= 0) s.held[btns[i].b2] = true;
    }
  }
  for (bool& l : latched) l = false;
  if (stickId >= 0) {
    float len = std::hypot(sdx, sdy), k = len > stickR ? stickR / len : 1;
    float mx = sdx * k / stickR, my = sdy * k / stickR;
    if (std::hypot(mx, my) < 0.2f) mx = my = 0;
    s.mx = mx; s.my = my;
    if (mx < -0.5f) s.held[In::L] = true;
    if (mx > 0.5f) s.held[In::R] = true;
    if (my < -0.5f) s.held[In::U] = true;
    if (my > 0.5f) s.held[In::D] = true;
  } else {
    s.mx = (s.held[In::R] ? 1.f : 0.f) - (s.held[In::L] ? 1.f : 0.f);
    s.my = (s.held[In::D] ? 1.f : 0.f) - (s.held[In::U] ? 1.f : 0.f);
  }
}

bool active() { return shown; }
void otherInput() { shown = false; }

void draw() {
  if (!shown) return;
  D::resetTransform();
  bool held[In::NB] = {};
  for (const Finger& f : fingers)
    for (int i : {f.origin, f.over})
      if (i >= 0 && i < (int)btns.size()) { if (btns[i].b1 >= 0) held[btns[i].b1] = true; }
  for (size_t i = 0; i < btns.size(); i++) {
    const Btn& b = btns[i];
    bool on = b.b1 >= 0 && held[b.b1];
    D::circle(b.x, b.y, b.r, withA(on ? b.col : BLACK, on ? 0.45f : 0.28f));
    D::arc(b.x, b.y, b.r, 0, 6.2832f, 2.5f * unit, withA(b.col, on ? 0.95f : 0.6f));
    if (b.label[0]) {
      float px = b.label[1] ? b.r * 0.36f : b.r * 0.7f;
      Txt::simple(b.label, b.x, b.y, px, withA(WHITE, on ? 1.f : 0.75f), CENTER, 0.16f);
    } else {  // d-pad arrow pointing away from the pad's centre
      float cxp = btns[0].x, cyp = (btns[0].y + btns[1].y) / 2;
      float ax = b.x - cxp, ay = b.y - cyp, L = std::hypot(ax, ay);
      if (std::fabs(ax) < 1 && std::fabs(ay) < 1) continue;
      ax /= L; ay /= L;
      float t = b.r * 0.45f;
      D::tri({b.x + ax * t, b.y + ay * t}, {b.x - ax * t * 0.6f - ay * t, b.y - ay * t * 0.6f + ax * t},
             {b.x - ax * t * 0.6f + ay * t, b.y - ay * t * 0.6f - ax * t}, withA(WHITE, on ? 1.f : 0.7f),
             withA(WHITE, on ? 1.f : 0.7f), withA(WHITE, on ? 1.f : 0.7f));
    }
  }
  if (!fightMode) return;
  float bx = stickId >= 0 ? sx : ghostX, by = stickId >= 0 ? sy : ghostY;
  D::circle(bx, by, stickR, withA(BLACK, stickId >= 0 ? 0.3f : 0.18f));
  D::arc(bx, by, stickR, 0, 6.2832f, 2.5f * unit, withA(WHITE, stickId >= 0 ? 0.5f : 0.25f));
  float len = std::hypot(sdx, sdy), k = len > stickR ? stickR / len : 1;
  D::circle(bx + sdx * k, by + sdy * k, stickR * 0.45f, withA(WHITE, stickId >= 0 ? 0.55f : 0.25f));
}
}  // namespace Touch
#endif
