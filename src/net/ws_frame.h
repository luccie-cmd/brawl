// WebSocket framing (RFC 6455), shared by the Linux client and the server.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace Ws {
enum Op : uint8_t { CONT = 0, TEXT = 1, BINARY = 2, CLOSE = 8, PING = 9, PONG = 10 };
constexpr size_t MAX_MSG = 8192;
using Bytes = std::vector<uint8_t>;

// maskKey 0 = unmasked (server side).
void encode(std::string& out, uint8_t op, const uint8_t* data, size_t n, uint32_t maskKey);

// Incremental decoder: call next() until it stops returning Message.
struct Decoder {
  enum Result { NeedMore, Message, Error };
  std::string buf;
  uint8_t op = 0;
  Bytes msg;
  Result next(bool requireMask);

 private:
  Bytes partial_;
  bool inFragment_ = false;
};
}  // namespace Ws
