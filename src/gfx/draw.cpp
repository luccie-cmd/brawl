#include "draw.h"
#include <algorithm>
#include <cmath>
#include "gl.h"

// ---------- Paint / Path ----------
Paint Paint::linear(Vec2 a, Vec2 b, Col ca, Col cb) {
  Paint p; p.kind = Linear; p.p0 = a; p.p1 = b; p.c0 = ca; p.c1 = cb; return p;
}
Paint Paint::linear3(Vec2 a, Vec2 b, Col ca, Col cm, Col cb) {
  Paint p = linear(a, b, ca, cb); p.cm = cm; p.mid = true; return p;
}
Paint Paint::radial(Vec2 c, float r, Col inner, Col outer) {
  Paint p; p.kind = Radial; p.p0 = c; p.r = r; p.c0 = inner; p.c1 = outer; return p;
}
Col Paint::at(Vec2 p) const {
  if (kind == Solid) return c0;
  float t;
  if (kind == Linear) {
    float dx = p1.x - p0.x, dy = p1.y - p0.y, L = dx * dx + dy * dy;
    t = L > 0 ? ((p.x - p0.x) * dx + (p.y - p0.y) * dy) / L : 0;
  } else {
    t = std::hypot(p.x - p0.x, p.y - p0.y) / r;
  }
  t = clampf(t, 0, 1);
  if (mid) return t < 0.5f ? mix(c0, cm, t * 2) : mix(cm, c1, (t - 0.5f) * 2);
  return mix(c0, c1, t);
}

Path& Path::quad(float cx, float cy, float x, float y, int seg) {
  Vec2 s = pts.empty() ? Vec2(cx, cy) : pts.back();
  for (int i = 1; i <= seg; i++) {
    float t = (float)i / seg, u = 1 - t;
    pts.push_back({u * u * s.x + 2 * u * t * cx + t * t * x, u * u * s.y + 2 * u * t * cy + t * t * y});
  }
  return *this;
}
Path& Path::cubic(float ax, float ay, float bx, float by, float x, float y, int seg) {
  Vec2 s = pts.empty() ? Vec2(ax, ay) : pts.back();
  for (int i = 1; i <= seg; i++) {
    float t = (float)i / seg, u = 1 - t;
    float k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t;
    pts.push_back({k0 * s.x + k1 * ax + k2 * bx + k3 * x, k0 * s.y + k1 * ay + k2 * by + k3 * y});
  }
  return *this;
}
Path& Path::arc(float cx, float cy, float r, float a0, float a1, int seg) {
  for (int i = 0; i <= seg; i++) {
    float a = a0 + (a1 - a0) * i / seg;
    pts.push_back({cx + std::cos(a) * r, cy + std::sin(a) * r});
  }
  return *this;
}
Path& Path::ellipse(float cx, float cy, float rx, float ry, float rot, float a0, float a1, int seg) {
  float cr = std::cos(rot), sr = std::sin(rot);
  for (int i = 0; i <= seg; i++) {
    float a = a0 + (a1 - a0) * i / seg, ex = std::cos(a) * rx, ey = std::sin(a) * ry;
    pts.push_back({cx + ex * cr - ey * sr, cy + ex * sr + ey * cr});
  }
  return *this;
}

// ---------- batcher state ----------
namespace {
struct Mat { float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0; };
struct State { Mat m; float alpha = 1; Col tint; float tintAmt = 0; bool add = false; };
std::vector<float> vb;
State st;
std::vector<State> stk;
bool glAdd = false;
float fbScale = 1, viewH = 900;

inline void V(Vec2 p, Col c) {
  const Mat& m = st.m;
  if (st.tintAmt > 0) { float a = c.a; c = mix(c, st.tint, st.tintAmt); c.a = a; }
  float v[6] = {m.a * p.x + m.c * p.y + m.e, m.b * p.x + m.d * p.y + m.f, c.r, c.g, c.b, c.a * st.alpha};
  vb.insert(vb.end(), v, v + 6);
}
int segs(float r) {
  int n = (int)(r * D::scaleFactor() * 0.45f) + 8;
  return n < 8 ? 8 : n > 64 ? 64 : n;
}
void glBlend(bool add) {
  if (add == glAdd) return;
  D::flush();
  glAdd = add;
  glBlendFunc(GL_SRC_ALPHA, add ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
}
}  // namespace

namespace D {
void init() { vb.reserve(1 << 20); }

void beginFrame(int fbw, int fbh, float W, float H) {
  glViewport(0, 0, fbw, fbh);
  fbScale = fbw / W; viewH = H;
  glMatrixMode(GL_PROJECTION); glLoadIdentity();
  glOrtho(0, W, H, 0, -1, 1);
  glMatrixMode(GL_MODELVIEW); glLoadIdentity();
  glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_TEXTURE_2D);
  glEnable(GL_BLEND); glEnable(GL_MULTISAMPLE);
  glAdd = true; glBlend(false);
  glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_COLOR_ARRAY);
  glClearColor(0.03f, 0.02f, 0.04f, 1); glClear(GL_COLOR_BUFFER_BIT);
  st = State(); stk.clear();
}
void endFrame() { flush(); noScissor(); }
void flush() {
  if (vb.empty()) return;
  glVertexPointer(2, GL_FLOAT, 6 * sizeof(float), vb.data());
  glColorPointer(4, GL_FLOAT, 6 * sizeof(float), vb.data() + 2);
  glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(vb.size() / 6));
  vb.clear();
}
void additive(bool on) { st.add = on; glBlend(on); }
void save() { stk.push_back(st); }
void restore() {
  if (stk.empty()) return;
  st = stk.back(); stk.pop_back();
  glBlend(st.add);
}
void setTransform(float a, float b, float c, float d, float e, float f) { st.m = {a, b, c, d, e, f}; }
void resetTransform() { st.m = Mat(); }
void translate(float x, float y) { Mat& m = st.m; m.e += m.a * x + m.c * y; m.f += m.b * x + m.d * y; }
void scale(float sx, float sy) { Mat& m = st.m; m.a *= sx; m.b *= sx; m.c *= sy; m.d *= sy; }
void rotate(float r) {
  float cs = std::cos(r), sn = std::sin(r);
  Mat m = st.m;
  st.m.a = m.a * cs + m.c * sn; st.m.b = m.b * cs + m.d * sn;
  st.m.c = -m.a * sn + m.c * cs; st.m.d = -m.b * sn + m.d * cs;
}
void setAlpha(float a) { st.alpha = a; }
float alpha() { return st.alpha; }
void setTint(Col c, float amt) { st.tint = c; st.tintAmt = amt; }
float scaleFactor() { return std::sqrt(std::fabs(st.m.a * st.m.d - st.m.b * st.m.c)); }
void scissor(float x, float y, float w, float h) {
  flush();
  glEnable(GL_SCISSOR_TEST);
  glScissor((int)(x * fbScale), (int)((viewH - y - h) * fbScale), (int)(w * fbScale), (int)(h * fbScale));
}
void noScissor() { flush(); glDisable(GL_SCISSOR_TEST); }

// ---------- primitives ----------
void tri(Vec2 a, Vec2 b, Vec2 c, Col ca, Col cb, Col cc) { V(a, ca); V(b, cb); V(c, cc); }
void quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Col ca, Col cb, Col cc, Col cd) {
  tri(a, b, c, ca, cb, cc); tri(a, c, d, ca, cc, cd);
}
void rect(float x, float y, float w, float h, Col c) { rectV(x, y, w, h, c, c); }
void rectV(float x, float y, float w, float h, Col t, Col b) {
  quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, t, t, b, b);
}
void rectH(float x, float y, float w, float h, Col l, Col r) {
  quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, l, r, r, l);
}
void rectStroke(float x, float y, float w, float h, float lw, Col c) {
  float k = lw / 2;
  rect(x - k, y - k, w + lw, lw, c); rect(x - k, y + h - k, w + lw, lw, c);
  rect(x - k, y + k, lw, h - lw, c); rect(x + w - k, y + k, lw, h - lw, c);
}
void circle(float x, float y, float r, Col c) { radial(x, y, r, c, c); }
void radial(float x, float y, float r, Col ci, Col co) {
  int n = segs(r);
  for (int i = 0; i < n; i++) {
    float a0 = TAU * i / n, a1 = TAU * (i + 1) / n;
    tri({x, y}, {x + std::cos(a0) * r, y + std::sin(a0) * r}, {x + std::cos(a1) * r, y + std::sin(a1) * r}, ci, co, co);
  }
}
void annulus(float x, float y, float r0, float r1, Col c0, Col c1) {
  int n = segs(r1);
  for (int i = 0; i < n; i++) {
    float a0 = TAU * i / n, a1 = TAU * (i + 1) / n, c0s = std::cos(a0), s0 = std::sin(a0), c1s = std::cos(a1), s1 = std::sin(a1);
    quad({x + c0s * r0, y + s0 * r0}, {x + c0s * r1, y + s0 * r1}, {x + c1s * r1, y + s1 * r1}, {x + c1s * r0, y + s1 * r0}, c0, c1, c1, c0);
  }
}
void ellipse(float x, float y, float rx, float ry, float rot, Col c) {
  Path p; p.ellipse(x, y, rx, ry, rot, 0, TAU, segs(std::fmax(rx, ry)));
  fill(p, Paint(c));
}
void arc(float x, float y, float r, float a0, float a1, float w, Col c) {
  int n = std::max(3, (int)(segs(r) * std::fabs(a1 - a0) / TAU) + 2);
  float ri = r - w / 2, ro = r + w / 2;
  for (int i = 0; i < n; i++) {
    float b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n;
    float c0 = std::cos(b0), s0 = std::sin(b0), c1 = std::cos(b1), s1 = std::sin(b1);
    quad({x + c0 * ri, y + s0 * ri}, {x + c0 * ro, y + s0 * ro}, {x + c1 * ro, y + s1 * ro}, {x + c1 * ri, y + s1 * ri}, c, c, c, c);
  }
}
void line(float x0, float y0, float x1, float y1, float w, Col c, bool caps) { line2(x0, y0, x1, y1, w, c, c, caps); }
void line2(float x0, float y0, float x1, float y1, float w, Col c0, Col c1, bool caps) {
  float dx = x1 - x0, dy = y1 - y0, L = std::hypot(dx, dy);
  if (L > 1e-4f) {
    float nx = -dy / L * w / 2, ny = dx / L * w / 2;
    quad({x0 + nx, y0 + ny}, {x1 + nx, y1 + ny}, {x1 - nx, y1 - ny}, {x0 - nx, y0 - ny}, c0, c1, c1, c0);
  }
  if (caps && w * scaleFactor() > 1.5f) { circle(x0, y0, w / 2, c0); circle(x1, y1, w / 2, c1); }
}
void fill(const Path& p, const Paint& paint) {
  size_t n = p.pts.size();
  if (n < 3) return;
  Vec2 c{0, 0};
  for (auto& q : p.pts) { c.x += q.x; c.y += q.y; }
  c = c * (1.f / n);
  Col cc = paint.at(c);
  for (size_t i = 0; i < n; i++) {
    const Vec2& a = p.pts[i];
    const Vec2& b = p.pts[(i + 1) % n];
    tri(c, a, b, cc, paint.at(a), paint.at(b));
  }
}
void stroke(const Path& p, float w, Col c, bool closed) {
  size_t n = p.pts.size();
  if (n < 2) return;
  size_t m = closed ? n : n - 1;
  for (size_t i = 0; i < m; i++) {
    const Vec2& a = p.pts[i];
    const Vec2& b = p.pts[(i + 1) % n];
    line(a.x, a.y, b.x, b.y, w, c, false);
  }
  if (w * scaleFactor() > 2.f) for (auto& q : p.pts) circle(q.x, q.y, w / 2, c);
}
void strip(const Vec2* L, const Vec2* R, int n, Col top, Col bot) {
  for (int i = 0; i + 1 < n; i++) {
    Col a = mix(top, bot, (float)i / (n - 1)), b = mix(top, bot, (float)(i + 1) / (n - 1));
    quad(L[i], L[i + 1], R[i + 1], R[i], a, b, b, a);
  }
}
Path roundRectPath(float x, float y, float w, float h, float r) {
  r = std::fmin(r, std::fmin(w / 2, h / 2));
  Path p;
  p.arc(x + w - r, y + r, r, -PI / 2, 0, 6).arc(x + w - r, y + h - r, r, 0, PI / 2, 6);
  p.arc(x + r, y + h - r, r, PI / 2, PI, 6).arc(x + r, y + r, r, PI, PI * 1.5f, 6);
  return p;
}
void roundRect(float x, float y, float w, float h, float r, const Paint& paint) { fill(roundRectPath(x, y, w, h, r), paint); }
void roundRectStroke(float x, float y, float w, float h, float r, float lw, Col c) {
  stroke(roundRectPath(x, y, w, h, r), lw, c, true);
}
}  // namespace D
