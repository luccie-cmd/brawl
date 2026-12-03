// Messages between the game and the matchmaking server (binary WebSocket
// messages; the first byte is the type).
#pragma once
#include <cstdint>

namespace Online {
constexpr const char* DEFAULT_SERVER = "wss://brawl.luccie.dev";
constexpr int CODE_LEN = 5;
constexpr int CAND_LEN = 12;  // public + LAN UDP endpoint
constexpr const char* CODE_CHARS = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";  // nothing that looks alike

enum ToServer : uint8_t {
  CREATE = 'C',  // version, candidates
  JOIN = 'J',    // version, candidates, code
  QUICK = 'Q',   // version, candidates
  KEEP = 'K',    // keep-alive
};
enum ToClient : uint8_t {
  ROOM = 'R',     // code
  WAITING = 'W',  // queued for a quick match
  MATCHED = 'M',  // isHost, token (8 bytes), partner's candidates
  ERR = 'E',      // ErrCode
  LEFT = 'L',     // partner disconnected from the server
};
constexpr uint8_t DATA = 'D';  // both ways: game packet, forwarded to the partner

enum ErrCode : uint8_t { NO_ROOM = 1, VERSION = 2, BUSY = 3 };
}  // namespace Online
