// Connect-by-code: STUN public-address discovery, UDP hole punching to every
// candidate address of the peer, and an optional relay fallback.
#include <cstring>
#include "joincode.h"
#include "relay.h"
#include "session.h"
#include "snapshot.h"
#include "stun.h"

bool Session::prepare() {
  t0_ = now();
  if (!sock_.open(0)) { fail("COULD NOT OPEN A UDP SOCKET"); return false; }
  codeMode_ = true;
  stunSrv_.clear();
  for (const char* s : Stun::servers()) {
    Addr a;
    if (Net::resolve(s, 3478, a)) stunSrv_.push_back(a);
  }
  Stun::newTxid(stunTx_);
  stunReq_ = Stun::request(stunTx_);
  prepStart_ = now();
  lastStun_ = -1;
  return true;
}

bool Session::codeReady() {
  if (!codeMode_) return false;
  bool ready = stunDone_ || now() - prepStart_ > 3.0 || stunSrv_.empty();
  if (ready && myCode.empty()) {
    PeerInfo me;
    me.pub = pub_;
    Net::resolve(Net::localIp(), sock_.localPort(), me.local);
    me.local.port = sock_.localPort();
    myCode = JoinCode::encode(me);
  }
  return ready;
}

bool Session::connectCode(const std::string& theirCode, const std::string& relayAddr) {
  PeerInfo p;
  if (!JoinCode::decode(theirCode, p)) { error = "THAT CODE IS NOT VALID - CHECK FOR TYPOS"; return false; }
  std::string a = JoinCode::normalize(myCode), b = JoinCode::normalize(theirCode);
  if (a == b) { error = "THAT IS YOUR OWN CODE - ENTER YOUR FRIEND'S"; return false; }
  cands_.clear();
  if (p.pub.valid()) cands_.push_back(p.pub);
  if (p.local.valid() && !(p.local == p.pub)) cands_.push_back(p.local);
  relayWanted_ = !relayAddr.empty() && Net::resolve(relayAddr, Relay::DEFAULT_PORT, relay_);
  if (!relayAddr.empty() && !relayWanted_) { error = "COULD NOT RESOLVE RELAY " + relayAddr; return false; }
  room_ = JoinCode::roomId(a, b);
  isHost = a < b;  // deterministic roles: both sides agree without talking
  peer = cands_.empty() ? Addr() : cands_[0];
  state = isHost ? NetState::Hosting : NetState::Joining;
  codeStart_ = joinStart_ = now();
  lastPunch_ = lastRelayJoin_ = 0;
  error.clear();
  return true;
}

bool Session::isCand(const Addr& a) const {
  for (const Addr& c : cands_) if (c == a) return true;
  return false;
}

bool Session::handleExtra(const Addr& from, const uint8_t* d, int n) {
  if (Stun::isStun(d, n)) {
    Addr m;
    if (!stunDone_ && Stun::parse(d, n, stunTx_, m)) { pub_ = m; stunDone_ = true; }
    return true;
  }
  if (relayWanted_ && from == relay_) {
    bool paired = false;
    if (Relay::parseJoined(d, n, room_, paired)) {
      relayCount_ = paired ? 2 : 1;
      if (paired && !isCand(relay_)) cands_.push_back(relay_);
      return true;
    }
  }
  return false;  // regular game packet (possibly forwarded by the relay)
}

void Session::pollConnect(double t) {
  // Keep asking STUN servers until one answers (needed for our code).
  if (!stunDone_ && !stunSrv_.empty() && t - lastStun_ > 0.4) {
    sock_.send(stunSrv_[stunIdx_++ % stunSrv_.size()], stunReq_.data(), (int)stunReq_.size());
    lastStun_ = t;
  }
  if (state != NetState::Hosting && state != NetState::Joining) return;
  // Hole punching: both sides fire packets at every candidate address of the
  // other. Outgoing packets open our NAT for the replies coming back.
  if (t - lastPunch_ > 0.1) {
    lastPunch_ = t;
    for (const Addr& c : cands_) {
      Writer w;
      if (isHost) sendTo(c, Pkt::PUNCH, w);
      else { w.put<uint32_t>((uint32_t)sizeof(GameSnap)); sendTo(c, Pkt::HELLO, w); }
    }
  }
  // Fallback: after a few seconds also meet in the relay room.
  if (relayWanted_ && t - codeStart_ > 1.5 && t - lastRelayJoin_ > 0.5) {
    std::vector<uint8_t> pk = Relay::joinPacket(room_);
    sock_.send(relay_, pk.data(), (int)pk.size());
    lastRelayJoin_ = t;
  }
  if (t - codeStart_ > 25) {
    if (!relayWanted_) fail("YOUR NETWORKS BLOCK DIRECT CONNECTIONS - ADD A RELAY SERVER");
    else if (relayCount_ < 0) fail("RELAY " + relay_.str() + " NEVER ANSWERED - CHECK ADDRESS, PORT FORWARD, FIREWALL");
    else if (relayCount_ < 2) fail("YOUR FRIEND NEVER REACHED THE RELAY - SAME RELAY ADDRESS? SWAPPED CODES?");
    else fail("PAIRED AT THE RELAY BUT THE HANDSHAKE FAILED - SAME GAME VERSION?");
  }
}

std::string Session::status() const {
  switch (state) {
    case NetState::Hosting:
      if (!codeMode_) return "WAITING FOR AN OPPONENT...";
      [[fallthrough]];
    case NetState::Joining:
      if (!codeMode_) return "CONNECTING TO " + peer.str() + "...";
      if (relayWanted_ && now() - codeStart_ > 1.5) {
        if (relayCount_ < 0) return now() - codeStart_ > 5 ? "RELAY IS NOT ANSWERING - STILL TRYING..." : "CONTACTING RELAY...";
        if (relayCount_ == 1) return "AT THE RELAY - WAITING FOR YOUR FRIEND...";
        return "PAIRED AT THE RELAY - CONNECTING...";
      }
      return "PUNCHING THROUGH NAT...";
    case NetState::Connected: return relayInUse_ ? "CONNECTED VIA RELAY" : "CONNECTED";
    case NetState::Failed: return error;
    default: return "";
  }
}
