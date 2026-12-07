// HTTP side of the streaming transport (see net/stream_proto.h): the event-stream
// response and the POST requests that carry client messages.
#pragma once
#include <cstdint>
#include <random>
#include <string>

namespace Streams {
struct Post {
  bool ok = false;
  std::string token;
  uint32_t seq = 0;
  size_t length = 0;    // Content-Length
};

bool isStream(const std::string& request);  // GET /s
bool isPost(const std::string& request);    // POST /p?...
Post parsePost(const std::string& request);
std::string newToken(std::mt19937_64& rng);
std::string head();                          // response headers for the event stream
std::string chunk(const std::string& data);  // one chunk of the streamed body
std::string reply(int code);                 // empty answer to a POST
}  // namespace Streams
