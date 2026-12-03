// Online play through the matchmaking server. Paired players can talk at once by
// relay (WebSocket); meanwhile both punch UDP packets at each other. As soon as a
// direct path answers it takes over, and the relay steps back in if it goes quiet.
#include <cstring>
#include <random>
#include "session.h"
#include "stun.h"

using namespace Online;

std::string Session::server = DEFAULT_SERVER;

namespace {
const Addr PARTNER{0xFFFFFFFFu, 1};      // stands for the partner on whichever path is in use
constexpr uint32_t PUNCH_MAGIC = 0x4E505649;
constexpr double DIRECT_OK = 0.8, DIRECT_SURE = 0.35;
enum : uint8_t { PING = 1, ACK = 2 };

void putAddr(std::vector<uint8_t>& v, const Addr& a) {
  const uint8_t* ip = (const uint8_t*)&a.ip;
  v.insert(v.end(), ip, ip + 4);
  v.push_back((uint8_t)(a.port >> 8)); v.push_back((uint8_t)a.port);
}
Addr getAddr(const uint8_t* b) {
  Addr a;
  std::memcpy(&a.ip, b, 4);
  a.port = (uint16_t)(b[4] << 8 | b[5]);
  return a;
}
}  // namespace

bool Session::find(Find how, const std::string& url, const std::string& code) {
  serverUrl = url;
  t0_ = now();
  online_ = true; how_ = how; wantCode_ = code;
  if (!sock_.open(0)) { fail("COULD NOT OPEN A UDP SOCKET"); return false; }
  if (!ws_.open(url)) { fail("BAD SERVER ADDRESS " + url); return false; }
  for (const char* s : Stun::servers()) { Addr a; if (Net::resolve(s, 3478, a)) stunSrv_.push_back(a); }
  Stun::newTxid(stunTx_);
  stunReq_ = Stun::request(stunTx_);
  state = NetState::Finding;
  return true;
}

bool Session::direct() const { return !online_ || now() - directSeen_ < DIRECT_OK; }

void Session::ask() {
  Addr local;
  Net::resolve(Net::localIp(), sock_.localPort(), local);
  local.port = sock_.localPort();
  std::vector<uint8_t> m = {(uint8_t)(how_ == Find::Quick ? QUICK : how_ == Find::Create ? CREATE : JOIN), Pkt::VERSION};
  putAddr(m, pub_);
  putAddr(m, local);
  if (how_ == Find::Join) m.insert(m.end(), wantCode_.begin(), wantCode_.end());
  ws_.send(m);
  asked_ = true;
}

void Session::onServer(const WsClient::Bytes& m) {
  if (m.empty()) return;
  if (m[0] == DATA) { handle(PARTNER, m.data() + 1, (int)m.size() - 1); return; }
  if (m[0] == ROOM) roomCode.assign(m.begin() + 1, m.end());
  if (m[0] == ERR && m.size() > 1) {
    fail(m[1] == NO_ROOM ? "NO ROOM WITH THAT CODE" : "YOUR FRIEND HAS A DIFFERENT GAME VERSION - UPDATE BOTH");
  }
  if (m[0] == MATCHED && m.size() == 10 + CAND_LEN && !matched_) {
    matched_ = true;
    isHost = m[1];
    std::memcpy(&token_, &m[2], 8);
    for (int i = 0; i < 2; i++) {
      Addr a = getAddr(&m[10 + i * 6]);
      if (a.valid()) cands_.push_back({a, 0});
    }
    peer = PARTNER;
    joinStart_ = now(); lastHello_ = -1;
    state = isHost ? NetState::Hosting : NetState::Joining;
  }
}

void Session::pollOnline(double t) {
  WsClient::Bytes m;
  while (ws_.recv(m)) { onServer(m); if (state == NetState::Failed) return; }
  if (!matched_ && ws_.state() == WsLink::Closed) { fail("CANNOT REACH THE ONLINE SERVER - TRY AGAIN LATER"); return; }
  if (!stunDone_ && !stunSrv_.empty() && t < 3 && t - lastStun_ > 0.3) {
    for (const Addr& a : stunSrv_) sock_.send(a, stunReq_.data(), (int)stunReq_.size());
    lastStun_ = t;
  }
  if (!asked_ && ws_.state() == WsLink::Open && (stunDone_ || stunSrv_.empty() || t > 1.5)) ask();
  if (t - lastKeep_ > 20) { ws_.send({KEEP}); lastKeep_ = t; }
  if (matched_) punch(t);
}

void Session::punch(double t) {
  bool up = t - directSeen_ < DIRECT_OK;
  if (t - lastPunch_ < (up ? 0.15 : t - joinStart_ < 15 ? 0.2 : 2.0)) return;
  lastPunch_ = t;
  Writer w;
  w.put<uint32_t>(PUNCH_MAGIC); w.put<uint8_t>(PING); w.put<uint64_t>(token_);
  for (const Cand& c : cands_) if (!up || c.addr == direct_) sock_.send(c.addr, w.b.data(), (int)w.b.size());
}

bool Session::onUdp(const Addr& from, const uint8_t* d, int n) {
  if (Stun::isStun(d, n)) {
    if (!stunDone_ && Stun::parse(d, n, stunTx_, pub_)) stunDone_ = true;
    return true;
  }
  if (!matched_) return true;
  Reader r(d, (size_t)n);
  if (r.get<uint32_t>() != PUNCH_MAGIC) {  // a game packet: only from addresses that proved themselves
    for (const Cand& c : cands_) if (c.addr == from && c.seen > 0) handle(PARTNER, d, n);
    return true;
  }
  uint8_t type = r.get<uint8_t>();
  if (r.get<uint64_t>() != token_ || !r.ok) return true;
  Cand* c = nullptr;
  for (Cand& k : cands_) if (k.addr == from) c = &k;
  if (!c) {  // the partner's router picked another port for us
    if (cands_.size() >= 8) return true;
    cands_.push_back({from, 0});
    c = &cands_.back();
  }
  double t = now();
  c->seen = t;
  if (type == PING) {
    Writer w;
    w.put<uint32_t>(PUNCH_MAGIC); w.put<uint8_t>(ACK); w.put<uint64_t>(token_);
    sock_.send(from, w.b.data(), (int)w.b.size());
  } else if (from == direct_ || t - directSeen_ > DIRECT_OK) {
    direct_ = from;
    directSeen_ = t;
  }
  return true;
}

// Direct when it is alive; the relay too whenever there is any doubt.
void Session::route(const std::vector<uint8_t>& packet) {
  double quiet = now() - directSeen_;
  if (quiet < DIRECT_OK) sock_.send(direct_, packet.data(), (int)packet.size());
  if (quiet < DIRECT_SURE) return;
  WsClient::Bytes m = {DATA};
  m.insert(m.end(), packet.begin(), packet.end());
  ws_.send(std::move(m), true);
}

std::string Session::status() const {
  switch (state) {
    case NetState::Finding:
      if (!asked_) return "CONTACTING SERVER...";
      return how_ == Find::Quick ? "LOOKING FOR AN OPPONENT..." : how_ == Find::Join ? "JOINING ROOM " + wantCode_ + "..." : "WAITING FOR YOUR FRIEND...";
    case NetState::Hosting: return online_ ? "OPPONENT FOUND - CONNECTING..." : "WAITING FOR AN OPPONENT...";
    case NetState::Joining: return online_ ? "OPPONENT FOUND - CONNECTING..." : "CONNECTING TO " + peer.str() + "...";
    case NetState::Connected: return !online_ ? "CONNECTED TO " + peer.str() : direct() ? "DIRECT CONNECTION" : "CONNECTED VIA SERVER";
    case NetState::Failed: return error;
    default: return "";
  }
}
