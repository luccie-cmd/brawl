// Optional UDP relay for networks where direct / hole-punched connections are
// impossible (strict NAT, client isolation, firewalled VLANs). Run it on any
// machine both players can reach:  ironvow --relay [port]
// Players with the same room id are paired; every other datagram is forwarded
// verbatim to the partner, so the game protocol works unchanged through it.
#pragma once
#include <cstdint>
#include <vector>
#include "socket.h"

namespace Relay {
constexpr uint16_t DEFAULT_PORT = 47821;
constexpr uint32_t MAGIC = 0x594C5249;  // "IRLY"
enum Type : uint8_t { JOIN = 1, JOINED = 2 };

std::vector<uint8_t> joinPacket(uint64_t room);
// Returns true if this datagram is a relay control message; `paired` tells
// whether both players are now in the room.
bool parseJoined(const uint8_t* d, int n, uint64_t room, bool& paired);

int runServer(uint16_t port);  // blocking; used by `--relay`
}  // namespace Relay
