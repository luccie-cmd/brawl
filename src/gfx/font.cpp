#include "font.h"
#include <cctype>
#include <cmath>
#include <vector>

// Glyphs on an 8 x 12 grid (y down). Each point is two chars: x digit (0-8)
// and y hex digit (0-d). Strokes are separated by spaces.
namespace {
const char* glyphSrc(char c) {
  switch (c) {
    case 'A': return "0c408c 2767";
    case 'B': return "0c005071745606 56787a5c0c";
    case 'C': return "826020020a2c6c8a";
    case 'D': return "005083895c0c00";
    case 'E': return "80000c8c 0666";
    case 'F': return "80000c 0666";
    case 'G': return "826020020a2c6c8a8656";
    case 'H': return "000c 808c 0686";
    case 'I': return "2060 404c 2c6c";
    case 'J': return "4080 808a6c2c0a";
    case 'K': return "000c 8007 358c";
    case 'L': return "000c8c";
    case 'M': return "0c0046808c";
    case 'N': return "0c008c80";
    case 'O': return "2060828a6c2c0a0220";
    case 'P': return "0c006082846606";
    case 'Q': return "2060828a6c2c0a0220 598c";
    case 'R': return "0c006082846606 468c";
    case 'S': return "82602002042666888a6c2c0a";
    case 'T': return "0080 404c";
    case 'U': return "000a2c6c8a80";
    case 'V': return "004c80";
    case 'W': return "002c456c80";
    case 'X': return "008c 800c";
    case 'Y': return "004680 464c";
    case 'Z': return "00800c8c";
    case '0': return "2060828a6c2c0a0220 721a";
    case '1': return "22404c 2c6c";
    case '2': return "02206082840c8c";
    case '3': return "00804565878a6c2c0a";
    case '4': return "6c600888";
    case '5': return "80000565878a6c0c";
    case '6': return "7030040a2c6c8a876505";
    case '7': return "00803c";
    case '8': return "206082846626040220 2666888a6c2c0a0826";
    case '9': return "87270502206082885c1c";
    case '.': return "2b2c";
    case ',': return "2b1d";
    case '!': return "2027 2b2c";
    case '?': return "02206082844748 4b4c";
    case '%': return "0c80 0020220200 6a8a8c6c6a";
    case ':': return "2425 2a2b";
    case '-': return "2666";
    case '_': return "0c8c";
    case '@': return "6a2c0a022060828868646444246848";
    case '+': return "2666 4448";
    case '/': return "0c80";
    case '(': return "40222a4c";
    case ')': return "00222a0c";
    case '\'': return "2022";
    case '<': return "61266b";
    case '>': return "21662b";
    case '=': return "2464 2868";
    default: return nullptr;
  }
}

struct Glyph {
  std::vector<std::vector<Vec2>> strokes;
  float adv = 7;
};

int hexv(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }

const Glyph& glyph(char c) {
  static Glyph table[128];
  static bool built = false;
  if (!built) {
    built = true;
    for (int i = 0; i < 128; i++) {
      const char* s = glyphSrc((char)i);
      if (!s) continue;
      Glyph& g = table[i];
      float maxX = 0;
      std::vector<Vec2> cur;
      for (const char* p = s;; ) {
        if (*p == ' ' || *p == 0) {
          if (!cur.empty()) g.strokes.push_back(cur);
          cur.clear();
          if (*p == 0) break;
          p++;
          continue;
        }
        float x = (float)(p[0] - '0'), y = (float)hexv(p[1]);
        maxX = std::fmax(maxX, x);
        cur.push_back({x, y});
        p += 2;
      }
      g.adv = maxX + 4;
    }
  }
  unsigned char u = (unsigned char)std::toupper((unsigned char)c);
  return table[u < 128 ? u : ' '];
}
}  // namespace

namespace Txt {
float width(const std::string& s, float px, float spacing) {
  float u = px * 0.7f / 12.f, w = 0;
  for (char c : s) w += glyph(c).adv * u + spacing;
  return s.empty() ? 0 : w - 4 * u - spacing;
}

void draw(const std::string& s, float x, float y, const TextStyle& ts) {
  const float cap = ts.px * 0.7f, u = cap / 12.f;
  const float w = width(s, ts.px, ts.spacing);
  const float x0 = ts.align == CENTER ? x - w / 2 : ts.align == RIGHT ? x - w : x;
  const float top = y - cap / 2;
  const float lw = std::fmax(1.2f, cap * ts.weight);

  auto pass = [&](float width, auto colorAt) {
    float cx = x0;
    for (char ch : s) {
      const Glyph& g = glyph(ch);
      for (auto& stroke : g.strokes) {
        for (size_t i = 0; i + 1 < stroke.size(); i++) {
          float ax = cx + stroke[i].x * u, ay = top + stroke[i].y * u;
          float bx = cx + stroke[i + 1].x * u, by = top + stroke[i + 1].y * u;
          D::line2(ax, ay, bx, by, width, colorAt(ay), colorAt(by), true);
        }
      }
      cx += g.adv * u + ts.spacing;
    }
  };
  if (ts.glowR > 0) {
    // Soft glow: feathered ribbons (bright core fading to zero) along every stroke.
    D::save();
    D::additive(true);
    const float hw = lw / 2 + ts.glowR;
    const Col core = mulA(ts.glow, 0.22f), edge = withA(ts.glow, 0);
    float cx = x0;
    for (char ch : s) {
      const Glyph& g = glyph(ch);
      for (auto& stroke : g.strokes) {
        for (size_t i = 0; i < stroke.size(); i++) {
          float ax = cx + stroke[i].x * u, ay = top + stroke[i].y * u;
          if (i == 0 || i + 1 == stroke.size()) D::radial(ax, ay, hw, mulA(core, 0.6f), edge);
          if (i + 1 >= stroke.size()) continue;
          float bx = cx + stroke[i + 1].x * u, by = top + stroke[i + 1].y * u;
          float dx = bx - ax, dy = by - ay, L = std::hypot(dx, dy);
          if (L < 1e-4f) continue;
          float nx = -dy / L * hw, ny = dx / L * hw;
          D::quad({ax, ay}, {bx, by}, {bx + nx, by + ny}, {ax + nx, ay + ny}, core, core, edge, edge);
          D::quad({ax, ay}, {bx, by}, {bx - nx, by - ny}, {ax - nx, ay - ny}, core, core, edge, edge);
        }
      }
      cx += g.adv * u + ts.spacing;
    }
    D::restore();
  }
  if (ts.outlineW > 0) pass(lw + ts.outlineW * 2, [&](float) { return ts.outline; });
  pass(lw, [&](float py) {
    return ts.grad ? mix(ts.col, ts.col2, clampf((py - top) / cap, 0, 1)) : ts.col;
  });
}

void simple(const std::string& s, float x, float y, float px, Col c, Align a, float weight) {
  TextStyle ts;
  ts.px = px; ts.col = c; ts.align = a; ts.weight = weight;
  draw(s, x, y, ts);
}
}  // namespace Txt
