#include "effects.h"
#include <algorithm>
#include <cmath>
#include "../gfx/draw.h"
#include "../game/types.h"
#include "../gfx/font.h"

namespace {
const float SLASH_ANG[NDIRS] = {0.9f, 0.05f, -0.7f, 1.4f, -1.3f};
}

void Effects::sparks(float x, float y, float dirX, int n, Col c, float speed, float spread) {
  for (int i = 0; i < n; i++) {
    float a = (dirX > 0 ? 0 : PI) + frand(-spread, spread), s = frand(speed * 0.4f, speed * 1.3f);
    P p{STREAK, x, y}; p.vx = std::cos(a) * s; p.vy = std::sin(a) * s - 2;
    p.life = frand(12, 26); p.max = 26; p.c = c; p.w = frand(1.5f, 3.5f); p.g = 0.35f;
    add(p);
  }
}
void Effects::burst(float x, float y, int n, Col c, float speed) {
  for (int i = 0; i < n; i++) {
    float a = frand() * TAU, s = frand(speed * 0.3f, speed);
    P p{STREAK, x, y}; p.vx = std::cos(a) * s; p.vy = std::sin(a) * s;
    p.life = frand(16, 30); p.max = 30; p.c = c; p.w = frand(1.5f, 3); p.g = 0.05f;
    add(p);
  }
}
void Effects::dust(float x, float y, int n, float dir) {
  for (int i = 0; i < n; i++) {
    P p{DUST, x + frand(-14, 14), y - 2};
    p.vx = frand(-2, 2) + dir * frand(1, 4); p.vy = frand(-2.5f, -0.5f);
    p.life = frand(20, 36); p.max = 36; p.r = frand(5, 11); p.c = rgb255(200, 190, 180);
    add(p);
  }
}
void Effects::launchTrail(float x, float y, float vx, float vy, Col team) {
  P smoke{DUST, x + frand(-6, 6), y + frand(-6, 6)};
  smoke.vx = -vx * 0.05f + frand(-0.5f, 0.5f); smoke.vy = -vy * 0.05f + frand(-0.6f, 0.2f);
  smoke.life = frand(24, 40); smoke.max = 40; smoke.r = frand(8, 15); smoke.c = rgb255(235, 230, 225);
  add(smoke);
  P streak{STREAK, x, y};
  streak.vx = vx * 0.55f; streak.vy = vy * 0.55f;
  streak.life = 10; streak.max = 10; streak.c = team; streak.w = 6; streak.g = 0;
  add(streak);
}

void Effects::ring(float x, float y, Col c, float r0, float r1, int life, float w) {
  P p{RING, x, y}; p.r0 = r0; p.r1 = r1; p.life = p.max = (float)life; p.c = c; p.w = w;
  add(p);
}
void Effects::slash(float x, float y, int dir, int facing, bool heavy) {
  P p{SLASH, x, y}; p.ang = SLASH_ANG[dir] * -facing; p.life = p.max = 12;
  p.len = heavy ? 150 : 100; p.w = heavy ? 16 : 9; p.c = heavy ? rgb255(255, 190, 110) : WHITE;
  add(p);
}
void Effects::koBlast(float x, float y, float ang, Col c) {
  P p{BEAM, x, y}; p.ang = ang; p.life = p.max = 55; p.c = c;
  add(p);
  ring(x, y, c, 20, 260, 40, 10);
  ring(x, y, WHITE, 10, 160, 26, 5);
  burst(x, y, 60, c, 22);
  burst(x, y, 30, WHITE, 14);
}
void Effects::text(float x, float y, const std::string& s, Col c, float size) {
  texts.push_back({x, y, s, c, size, 60, 60});
}

void Effects::update() {
  for (P& o : parts) {
    o.life--;
    if (o.k == STREAK) { o.x += o.vx; o.y += o.vy; o.vy += o.g; o.vx *= 0.94f; o.vy *= 0.94f; }
    else if (o.k == DUST) { o.x += o.vx; o.y += o.vy; o.vx *= 0.93f; o.vy *= 0.95f; o.r *= 1.015f; }
  }
  parts.erase(std::remove_if(parts.begin(), parts.end(), [](const P& p) { return p.life <= 0; }), parts.end());
  for (T& t : texts) { t.life--; t.y -= 0.6f; }
  texts.erase(std::remove_if(texts.begin(), texts.end(), [](const T& t) { return t.life <= 0; }), texts.end());
  shake *= 0.86f; if (shake < 0.3f) shake = 0;
  flash *= 0.88f; if (flash < 0.01f) flash = 0;
}

void Effects::draw() const {
  for (const P& o : parts) {
    if (o.k != DUST) continue;
    D::circle(o.x, o.y, o.r, withA(o.c, o.life / o.max * 0.35f));
  }
  D::save();
  D::additive(true);
  for (const P& o : parts) {
    float a = o.life / o.max;
    if (o.k == STREAK) {
      D::line(o.x, o.y, o.x - o.vx * 1.8f, o.y - o.vy * 1.8f, o.w, withA(o.c, a));
    } else if (o.k == RING) {
      float r = lerpf(o.r0, o.r1, easeOut(1 - a));
      D::arc(o.x, o.y, r, 0, TAU, o.w * a + 0.5f, withA(o.c, a));
    } else if (o.k == SLASH) {
      // Crescent ribbon that fades toward both tips.
      D::save(); D::translate(o.x, o.y); D::rotate(o.ang);
      float L = o.len * (0.6f + 0.4f * (1 - a)), w = o.w * a;
      const int N = 14;
      for (int i = 0; i < N; i++) {
        float s0 = (float)i / N, s1 = (float)(i + 1) / N;
        auto top = [&](float s) { return Vec2(-L / 2 + L * s, -2 * s * (1 - s) * w * 2); };
        auto bot = [&](float s) { return Vec2(-L / 2 + L * s, 2 * s * (1 - s) * w * 0.6f); };
        Col c0 = withA(o.c, a * (1 - std::fabs(2 * s0 - 1))), c1 = withA(o.c, a * (1 - std::fabs(2 * s1 - 1)));
        D::quad(top(s0), top(s1), bot(s1), bot(s0), c0, c1, c1, c0);
      }
      D::restore();
    } else if (o.k == BEAM) {
      D::save(); D::translate(o.x, o.y); D::rotate(o.ang);
      float w = 120 * a, L = 2600;
      Col e = withA(o.c, 0), m = withA(o.c, a * 0.8f), core = withA(WHITE, a);
      D::rectV(-40, -w, L, w * 0.6f, e, m);
      D::rectV(-40, -w * 0.4f, L, w * 0.4f, m, core);
      D::rectV(-40, 0, L, w * 0.4f, core, m);
      D::rectV(-40, w * 0.4f, L, w * 0.6f, m, e);
      D::restore();
    }
  }
  D::restore();

  for (const T& t : texts) {
    float k = 1 - (float)t.life / t.max;
    float pop = k < 0.12f ? 0.6f + (k / 0.12f) * 0.55f : 1.15f - std::fmin(0.15f, (k - 0.12f) * 0.5f);
    float al = t.life < 18 ? t.life / 18.f : 1.f;
    TextStyle ts;
    ts.px = t.size * pop; ts.col = withA(t.c, al); ts.weight = 0.17f;
    ts.outline = withA(rgb255(10, 6, 14), 0.9f * al); ts.outlineW = 3;
    ts.glow = withA(t.c, al); ts.glowR = 12;
    Txt::draw(t.s, t.x, t.y, ts);
  }
}

void Effects::drawScreen(const View& v) const {
  if (flash > 0.01f) D::rect(v.x, v.y, v.w, v.h, withA(flashCol, flash));
}
