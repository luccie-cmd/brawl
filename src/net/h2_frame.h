// Minimal HTTP/2 framing (RFC 9113) for the client links: building frames, HPACK
// literal header fields (never indexed, no Huffman; RFC 7541), and reading frames.
#pragma once
#include <cstdint>
#include <string>

namespace H2 {
enum Type : uint8_t { DATA = 0, HEADERS = 1, RST_STREAM = 3, SETTINGS = 4, PING = 6, GOAWAY = 7, WINDOW_UPDATE = 8 };
enum Flag : uint8_t { END_STREAM = 0x1, ACK = 0x1, END_HEADERS = 0x4, PADDED = 0x8, PRIORITY = 0x20 };
enum Setting : uint16_t { ENABLE_PUSH = 2, INITIAL_WINDOW_SIZE = 4 };
extern const char* const PREFACE;
constexpr uint32_t MAX_FRAME = 16384;  // the default every peer accepts

struct Frame {
  uint8_t type = 0, flags = 0;
  uint32_t stream = 0;
  std::string payload;
};

std::string u32(uint32_t v);
uint32_t get32(const std::string& s, size_t at);
void frame(std::string& out, uint8_t type, uint8_t flags, uint32_t stream, const std::string& payload);
void field(std::string& block, const std::string& name, const std::string& value);  // name in lower case
std::string setting(uint16_t id, uint32_t value);
int next(std::string& buf, Frame& f);  // 1 = popped a frame, 0 = need more bytes, -1 = invalid
std::string data(const Frame& f);      // DATA payload without padding
int status(const Frame& f);            // HEADERS: first digit of :status if it leads the block, else 0
}  // namespace H2
