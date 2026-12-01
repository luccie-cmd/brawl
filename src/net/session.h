// Peer-to-peer session: host/join handshake, lobby state sync, keep-alive,
// ping, and match start. Gameplay packets are forwarded to the active NetMatch.
#pragma once
#include <string>
#include "../game/game.h"
#include "packet.h"
#include "socket.h"

enum class NetState { Off, Hosting, Joining, Connected, Failed };

struct LobbyInfo { uint8_t ch = 0, ready = 0, stage = 0, stocks = 3; };

class NetMatch;

class Session {
 public:
  NetState state = NetState::Off;
  bool isHost = false;
  std::string error;
  Addr peer;
  LobbyInfo mine, theirs;
  uint16_t matchId = 0;
  bool startPending = false;  // a match should be launched by the lobby
  MatchCfg startCfg;
  NetMatch* match = nullptr;  // receives INPUT / SNAP packets
  int pingMs = 0;

  bool host(uint16_t port);
  bool join(const std::string& address);
  void poll();   // once per tick: receive, dispatch, heartbeats, timeouts
  void leave();  // politely disconnect
  void send(uint8_t type, const Writer& body);

 private:
  UdpSocket sock_;
  double t0_ = 0, lastRecv_ = 0, lastSend_ = 0, lastHello_ = 0, joinStart_ = 0, lastStart_ = 0;
  uint32_t echo_ = 0, echoAt_ = 0;  // peer's last timestamp + when we received it
  bool startUnacked_ = false;

  double now() const;
  uint32_t nowMs() const { return (uint32_t)(now() * 1000.0); }
  void fail(const std::string& why);
  void handle(const Addr& from, const uint8_t* data, int n);
  void sendTo(const Addr& to, uint8_t type, const Writer& body);
  void sendStart();
  void beginStart();
};
