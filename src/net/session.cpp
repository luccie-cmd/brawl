#include "session.h"
#include <algorithm>
#include <chrono>
#include <random>
#include "netmatch.h"
#include "snapshot.h"

double Session::now() const {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count() - t0_;
}

bool Session::host(uint16_t port) {
  t0_ = now();
  if (!sock_.open(port)) { fail("COULD NOT OPEN UDP PORT " + std::to_string(port)); return false; }
  isHost = true;
  state = NetState::Hosting;
  return true;
}

bool Session::join(const std::string& address) {
  t0_ = now();
  if (!Net::resolve(address, Net::DEFAULT_PORT, peer)) { fail("COULD NOT RESOLVE " + address); return false; }
  if (!sock_.open(0)) { fail("COULD NOT OPEN A UDP SOCKET"); return false; }
  isHost = false;
  state = NetState::Joining;
  joinStart_ = now();
  lastHello_ = -1;
  return true;
}

void Session::leave() {
  if (state == NetState::Connected) for (int i = 0; i < 3; i++) send(Pkt::BYE, Writer());
  sock_.close();
  ws_.close();
  state = NetState::Off;
  match = nullptr;
}

void Session::sendTo(const Addr& to, uint8_t type, const Writer& body) {
  Writer w;
  w.put<uint32_t>(Pkt::MAGIC); w.put<uint8_t>(Pkt::VERSION); w.put<uint8_t>(type);
  w.put<uint16_t>(matchId); w.put<uint32_t>(nowMs());
  w.put<uint32_t>(echo_ ? echo_ + (nowMs() - echoAt_) : 0);  // exclude our hold time from their RTT
  w.bytes(body.b.data(), body.b.size());
  if (online_) route(w.b);
  else sock_.send(to, w.b.data(), (int)w.b.size());
  lastSend_ = now();
}

void Session::sendStart() {
  Writer w;
  w.put<uint8_t>((uint8_t)startCfg.players[0].ch); w.put<uint8_t>((uint8_t)startCfg.players[1].ch);
  w.put<uint8_t>((uint8_t)startCfg.stage); w.put<uint8_t>((uint8_t)startCfg.stocks);
  w.put<uint32_t>(startCfg.seed);
  send(Pkt::START, w);
}

void Session::beginStart() {
  int lastMap = matchId ? startCfg.stage : -1;
  matchId++;
  startCfg = MatchCfg();
  startCfg.players[0] = {mine.ch, -1, false};
  startCfg.players[1] = {theirs.ch, -1, false};
  startCfg.stage = mine.stage % NSTAGES;
  if (randomMap()) {
    std::random_device rd;
    do startCfg.stage = (int)(rd() % NSTAGES); while (startCfg.stage == lastMap);  // never twice in a row
  }
  startCfg.stocks = mine.stocks;
  startCfg.seed = nowMs() * 2654435761u | 1;
  startPending = true;
  startUnacked_ = true;
  sendStart();
  lastStart_ = now();
}

void Session::poll() {
  uint8_t buf[2048];
  Addr from;
  int n;
  while (sock_.isOpen() && (n = sock_.recv(from, buf, sizeof buf)) >= 0)
    if (!online_ || !onUdp(from, buf, n)) handle(from, buf, n);
  double t = now();

  if (online_ && state != NetState::Failed) pollOnline(t);
  if (online_ && state == NetState::Hosting && t - joinStart_ > 10) fail("OPPONENT DID NOT RESPOND");
  if (state == NetState::Joining) {
    if (t - lastHello_ > 0.25) {
      Writer w;
      w.put<uint32_t>((uint32_t)sizeof(GameSnap));
      send(Pkt::HELLO, w);
      lastHello_ = t;
    }
    if (t - joinStart_ > 10) fail(online_ ? "OPPONENT DID NOT RESPOND" : "NO RESPONSE FROM " + peer.str());
  }
  if (state != NetState::Connected) return;
  if (t - lastRecv_ > 6) { fail("CONNECTION LOST"); return; }
  if (!match && t - lastSend_ > 0.1) {
    Writer w;
    w.put<uint8_t>(mine.ch); w.put<uint8_t>(mine.ready); w.put<uint8_t>(mine.stage); w.put<uint8_t>(mine.stocks);
    send(Pkt::LOBBY, w);
  }
  if (isHost && !match && !startPending && mine.ready && theirs.ready) beginStart();
  if (isHost && startUnacked_ && t - lastStart_ > 0.1) { sendStart(); lastStart_ = t; }
}

void Session::handle(const Addr& from, const uint8_t* data, int n) {
  Reader r(data, (size_t)n);
  uint32_t magic = r.get<uint32_t>();
  uint8_t ver = r.get<uint8_t>(), type = r.get<uint8_t>();
  uint16_t mid = r.get<uint16_t>();
  uint32_t time = r.get<uint32_t>(), echo = r.get<uint32_t>();
  if (!r.ok || magic != Pkt::MAGIC) return;

  if (type == Pkt::HELLO && isHost) {
    uint32_t snapSize = r.get<uint32_t>();
    Writer w;
    if (ver != Pkt::VERSION || snapSize != sizeof(GameSnap)) { w.put<uint8_t>(Pkt::R_VERSION); sendTo(from, Pkt::REJECT, w); return; }
    if (state == NetState::Connected && !(from == peer)) {
      w.put<uint8_t>(Pkt::R_FULL);
      sendTo(from, Pkt::REJECT, w);
      return;
    }
    if (state != NetState::Hosting && state != NetState::Connected) return;
    peer = from;
    state = NetState::Connected;
    lastRecv_ = now();
    sendTo(from, Pkt::WELCOME, Writer());
    return;
  }
  if (!(from == peer) || ver != Pkt::VERSION) return;

  lastRecv_ = now();
  echo_ = time;
  echoAt_ = nowMs();
  if (echo) {
    int rtt = (int)(nowMs() - echo);
    if (rtt >= 0 && rtt < 5000) pingMs = pingMs ? (pingMs * 7 + rtt) / 8 : rtt;
  }
  switch (type) {
    case Pkt::WELCOME:
      if (state == NetState::Joining) state = NetState::Connected;
      break;
    case Pkt::REJECT:
      fail(r.get<uint8_t>() == Pkt::R_FULL ? "HOST IS ALREADY IN A GAME" : "VERSION MISMATCH - UPDATE BOTH GAMES");
      break;
    case Pkt::LOBBY:
      if (time < lobbyTime_) break;
      lobbyTime_ = time;
      theirs.ch = r.get<uint8_t>() % NCHARS; theirs.ready = r.get<uint8_t>();
      theirs.stage = r.get<uint8_t>() % NSTAGES; theirs.stocks = r.get<uint8_t>();
      break;
    case Pkt::START:
      if (!isHost && mid != matchId) {
        matchId = mid;
        startCfg = MatchCfg();
        startCfg.players[0] = {r.get<uint8_t>() % NCHARS, -1, false};
        startCfg.players[1] = {r.get<uint8_t>() % NCHARS, -1, false};
        startCfg.stage = r.get<uint8_t>() % NSTAGES;
        startCfg.stocks = std::max(1, std::min(5, (int)r.get<uint8_t>()));
        startCfg.seed = r.get<uint32_t>();
        if (r.ok) startPending = true;
      }
      break;
    case Pkt::INPUT:
    case Pkt::SNAP:
      if (mid != matchId) break;
      if (isHost) startUnacked_ = false;
      if (match) match->onPacket(type, r);
      break;
    case Pkt::BYE:
      fail("OPPONENT LEFT THE GAME");
      break;
    default: break;
  }
}
