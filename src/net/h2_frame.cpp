#include "h2_frame.h"

namespace {
void integer(std::string& out, size_t v, int prefixBits, uint8_t first) {
  size_t max = (1u << prefixBits) - 1;
  if (v < max) { out += (char)(first | v); return; }
  out += (char)(first | max);
  for (v -= max; v >= 128; v >>= 7) out += (char)(0x80 | (v & 127));
  out += (char)v;
}
void literal(std::string& out, const std::string& s) {
  integer(out, s.size(), 7, 0);  // H = 0: raw octets
  out += s;
}

// First character of a HPACK string literal starting at p[i] (handles the Huffman
// codes of the digits 1-5, enough to classify a status code).
int firstDigit(const std::string& p, size_t i) {
  if (i + 1 >= p.size()) return 0;
  uint8_t len = (uint8_t)p[i], c = (uint8_t)p[i + 1];
  if (!(len & 0x80)) return c >= '1' && c <= '5' ? c - '0' : 0;
  if ((c >> 3) == 0x01) return 1;  // 00001
  if ((c >> 3) == 0x02) return 2;  // 00010
  if ((c >> 2) == 0x19) return 3;  // 011001
  if ((c >> 2) == 0x1a) return 4;  // 011010
  if ((c >> 2) == 0x1b) return 5;  // 011011
  return 0;
}
}  // namespace

namespace H2 {
const char* const PREFACE = "PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n";

std::string u32(uint32_t v) {
  return {(char)(v >> 24), (char)(v >> 16 & 255), (char)(v >> 8 & 255), (char)(v & 255)};
}
uint32_t get32(const std::string& s, size_t at) {
  const uint8_t* p = (const uint8_t*)s.data() + at;
  return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

void frame(std::string& out, uint8_t type, uint8_t flags, uint32_t stream, const std::string& payload) {
  size_t n = payload.size();
  out += (char)(n >> 16 & 255);
  out += (char)(n >> 8 & 255);
  out += (char)(n & 255);
  out += (char)type;
  out += (char)flags;
  out += u32(stream & 0x7fffffff);
  out += payload;
}

void field(std::string& block, const std::string& name, const std::string& value) {
  block += (char)0x10;  // literal header field never indexed, new name
  literal(block, name);
  literal(block, value);
}

std::string setting(uint16_t id, uint32_t value) { return std::string{(char)(id >> 8), (char)(id & 255)} + u32(value); }

int next(std::string& buf, Frame& f) {
  if (buf.size() < 9) return 0;
  const uint8_t* h = (const uint8_t*)buf.data();
  size_t n = (size_t)h[0] << 16 | (size_t)h[1] << 8 | h[2];
  if (n > (1u << 20)) return -1;
  if (buf.size() < 9 + n) return 0;
  f.type = h[3];
  f.flags = h[4];
  f.stream = get32(buf, 5) & 0x7fffffff;
  f.payload.assign(buf, 9, n);
  buf.erase(0, 9 + n);
  return 1;
}

std::string data(const Frame& f) {
  if (!(f.flags & PADDED)) return f.payload;
  if (f.payload.empty()) return "";
  size_t pad = (uint8_t)f.payload[0];
  if (1 + pad > f.payload.size()) return "";
  return f.payload.substr(1, f.payload.size() - 1 - pad);
}

int status(const Frame& f) {
  const std::string& p = f.payload;
  size_t i = 0;
  if (f.flags & PADDED) i += 1;
  if (f.flags & PRIORITY) i += 5;
  if (i >= p.size()) return 0;
  uint8_t b = (uint8_t)p[i];
  // RFC 7541 static table: 8..14 = :status 200 204 206 304 400 404 500.
  static const int CLASS[7] = {2, 2, 2, 3, 4, 4, 5};
  if (b & 0x80) { int idx = b & 0x7f; return idx >= 8 && idx <= 14 ? CLASS[idx - 8] : 0; }
  int idx = (b & 0xc0) == 0x40 ? (b & 0x3f) : (b & 0xe0) == 0 ? (b & 0x0f) : -1;
  if (idx < 8 || idx > 14) return 0;  // also excludes literals with a new name
  return firstDigit(p, i + 1);
}
}  // namespace H2
