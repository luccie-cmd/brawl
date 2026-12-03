// Online session: matchmaking (or direct LAN host/join), lobby state sync,
// keep-alive, ping, and match start. Gameplay packets go to the active NetMatch.
#pragma once
#include <string>
#include <vector>
#include "../game/game.h"
#include "online_proto.h"
#include "packet.h"
#include "socket.h"
#include "ws_client.h"

enum class NetState { Off, Finding, Hosting, Joining, Connected, Failed };
enum class Find { Quick, Create, Join };

struct LobbyInfo { uint8_t ch = 0, ready = 0, stage = 0, stocks = 3; };

class NetMatch;

class Session {
 public:
  static std::string server;  // matchmaking server URL (--server overrides)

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
  bool find(Find how, const std::string& code = "");  // via the matchmaking server
  std::string roomCode;                                // set once our room exists
  bool online() const { return online_; }
  bool randomMap() const { return online_ && how_ == Find::Quick; }  // quick matches: new map every time
  bool direct() const;                                 // currently peer-to-peer (not relayed)
  std::string status() const;

  void poll();   // once per tick: receive, dispatch, heartbeats, timeouts
  void leave();  // politely disconnect
  void send(uint8_t type, const Writer& body) { sendTo(peer, type, body); }

 private:
  UdpSocket sock_;
  double t0_ = 0, lastRecv_ = 0, lastSend_ = 0, lastHello_ = 0, joinStart_ = 0, lastStart_ = 0;
  uint32_t echo_ = 0, echoAt_ = 0;  // peer's last timestamp + when we received it
  uint32_t lobbyTime_ = 0;          // packets can overtake each other on two paths
  bool startUnacked_ = false;

  // Online play (session_online.cpp)
  struct Cand { Addr addr; double seen; };
  bool online_ = false, asked_ = false, matched_ = false, stunDone_ = false;
  Find how_ = Find::Quick;
  WsClient ws_;
  std::vector<Addr> stunSrv_;
  std::vector<uint8_t> stunReq_;
  uint8_t stunTx_[12] = {};
  Addr pub_, direct_;
  std::string wantCode_;
  uint64_t token_ = 0;
  std::vector<Cand> cands_;  // addresses the partner may be reachable at
  double lastStun_ = -1, lastPunch_ = 0, lastKeep_ = 0, directSeen_ = -10;
  void pollOnline(double t);
  void ask();
  void onServer(const WsClient::Bytes& m);
  void punch(double t);
  bool onUdp(const Addr& from, const uint8_t* data, int n);  // true = fully handled
  void route(const std::vector<uint8_t>& packet);

  double now() const;
  uint32_t nowMs() const { return (uint32_t)(now() * 1000.0); }
  void fail(const std::string& why) { state = NetState::Failed; error = why; }
  void handle(const Addr& from, const uint8_t* data, int n);
  void sendTo(const Addr& to, uint8_t type, const Writer& body);
  void sendStart();
  void beginStart();
};
