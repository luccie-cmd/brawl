// Minimal STUN (RFC 5389) binding request/response, used to learn this machine's
// public (NAT-mapped) address so peers on different networks can find each other.
#pragma once
#include <cstdint>
#include <vector>
#include "socket.h"

namespace Stun {
constexpr uint32_t COOKIE = 0x2112A442;
// Public STUN servers tried in order (plain UDP, no account needed).
const std::vector<const char*>& servers();
void newTxid(uint8_t txid[12]);
std::vector<uint8_t> request(const uint8_t txid[12]);
bool isStun(const uint8_t* d, int n);
bool parse(const uint8_t* d, int n, const uint8_t txid[12], Addr& mapped);
}  // namespace Stun
