// Connection codes: a player's public + LAN UDP endpoints packed into a short,
// typo-tolerant text code (e.g. "K3XQ-7M2P-..."). Players swap codes over chat.
#pragma once
#include <cstdint>
#include <string>
#include "socket.h"

struct PeerInfo {
  Addr pub;    // address as seen from the internet (via STUN); may be empty
  Addr local;  // LAN address
};

namespace JoinCode {
std::string encode(const PeerInfo& p);
bool decode(const std::string& text, PeerInfo& out);
std::string normalize(const std::string& text);  // upper-case, no separators
// Same value on both machines regardless of who is who (used as relay room id).
uint64_t roomId(const std::string& codeA, const std::string& codeB);
}  // namespace JoinCode
