#include "ws_frame.h"

namespace Ws {
void encode(std::string& out, uint8_t op, const uint8_t* data, size_t n, uint32_t key) {
  uint8_t m = key ? 0x80 : 0;
  out += (char)(0x80 | op);
  if (n < 126) out += (char)(m | n);
  else { out += (char)(m | 126); out += (char)(n >> 8); out += (char)n; }
  if (!key) { out.append((const char*)data, n); return; }
  uint8_t k[4] = {(uint8_t)(key >> 24), (uint8_t)(key >> 16), (uint8_t)(key >> 8), (uint8_t)key};
  out.append((const char*)k, 4);
  for (size_t i = 0; i < n; i++) out += (char)(data[i] ^ k[i & 3]);
}

Decoder::Result Decoder::next(bool requireMask) {
  for (;;) {
    const uint8_t* b = (const uint8_t*)buf.data();
    if (buf.size() < 2) return NeedMore;
    bool fin = b[0] & 0x80, masked = b[1] & 0x80;
    uint8_t o = b[0] & 0x0F;
    size_t n = b[1] & 0x7F, head = 2;
    if (n == 127 || (b[0] & 0x70) || (requireMask && !masked)) return Error;
    if (n == 126) {
      if (buf.size() < 4) return NeedMore;
      n = (size_t)b[2] << 8 | b[3];
      head = 4;
    }
    if (n > MAX_MSG) return Error;
    const size_t total = head + (masked ? 4 : 0) + n;
    if (buf.size() < total) return NeedMore;
    const uint8_t* key = b + head;
    const uint8_t* p = key + (masked ? 4 : 0);
    Bytes data(p, p + n);
    if (masked) for (size_t i = 0; i < n; i++) data[i] ^= key[i & 3];
    buf.erase(0, total);

    if (o >= 8) {  // control frames may arrive between fragments
      if (!fin || n > 125) return Error;
      op = o; msg.swap(data);
      return Message;
    }
    if ((o == CONT) != inFragment_ || partial_.size() + n > MAX_MSG) return Error;
    partial_.insert(partial_.end(), data.begin(), data.end());
    inFragment_ = !fin;
    if (!fin) continue;
    op = BINARY;
    msg.swap(partial_);
    partial_.clear();
    return Message;
  }
}
}  // namespace Ws
