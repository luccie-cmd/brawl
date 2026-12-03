// Matchmaking: rooms with short codes, a quick-match queue, and forwarding of
// game packets between two paired players. Knows nothing about sockets.
#pragma once
#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <vector>

class Hub {
 public:
  using Bytes = std::vector<uint8_t>;
  struct Out { int to; Bytes msg; bool realtime; };
  std::vector<Out> outbox;  // messages to deliver; drained by the caller

  bool message(int id, const Bytes& m);  // false = protocol violation, drop the client
  void gone(int id);
  size_t matches() const;

 private:
  struct Player { uint8_t version = 0; Bytes cand; std::string room; int partner = -1, misses = 0; };
  std::map<int, Player> players_;
  std::map<std::string, int> rooms_;  // code -> waiting player
  std::map<uint8_t, int> quick_;      // game version -> waiting player
  std::mt19937_64 rng_{std::random_device{}()};

  void send(int to, Bytes m, bool realtime = false) { outbox.push_back({to, std::move(m), realtime}); }
  void stopWaiting(int id);
  void pair(int host, int guest);
};
