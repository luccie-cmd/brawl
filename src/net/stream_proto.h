// HTTP streaming transport for the matchmaking server, for networks where only
// HTTP/2+ gets through (Cloudflare blocks HTTP/1.x, and it carries WebSockets only
// over HTTP/1.1). It carries the same messages a WebSocket would:
//   GET  /s                     text/event-stream. The first event is "data: !<token>",
//                               then one "data: <base64 message>" event per message;
//                               ":" comment lines are keep-alives.
//   POST /p?t=<token>&n=<seq>   client -> server messages, body = [u16 big-endian
//                               length][bytes]...; seq counts POSTs from 0 and the server
//                               applies them in that order.
#pragma once
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace StreamProto {
using Bytes = std::vector<uint8_t>;
constexpr const char* STREAM_PATH = "/s";
constexpr const char* POST_PATH = "/p";
constexpr size_t MAX_BODY = 65536;

std::string base64(const uint8_t* d, size_t n);
bool unbase64(const std::string& s, Bytes& out);
std::string event(const uint8_t* d, size_t n);   // "data: <base64>\n\n"
void pack(std::string& body, const uint8_t* d, size_t n);
bool unpack(const std::string& body, std::vector<Bytes>& out);

// Client side: turns the event stream back into messages.
struct Parser {
  std::string buf, token;
  bool bad = false;  // something other than our events (e.g. an HTML error page)
  void feed(const char* d, size_t n, std::deque<Bytes>& out);
};
}  // namespace StreamProto
