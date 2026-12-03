#include "hub.h"
#include <cstring>
#include "../net/online_proto.h"

using namespace Online;

void Hub::stopWaiting(int id) {
  Player& p = players_[id];
  if (!p.room.empty()) { rooms_.erase(p.room); p.room.clear(); }
  auto q = quick_.find(p.version);
  if (q != quick_.end() && q->second == id) quick_.erase(q);
}

void Hub::pair(int host, int guest) {
  stopWaiting(host);
  stopWaiting(guest);
  uint64_t token = rng_();  // lets the two games recognise each other's UDP packets
  int ids[2] = {host, guest};
  for (int i = 0; i < 2; i++) {
    const Player& other = players_[ids[1 - i]];
    Bytes m = {MATCHED, (uint8_t)(i == 0)};
    m.resize(10);
    std::memcpy(&m[2], &token, 8);
    m.insert(m.end(), other.cand.begin(), other.cand.end());
    players_[ids[i]].partner = ids[1 - i];
    send(ids[i], m);
  }
}

bool Hub::message(int id, const Bytes& m) {
  if (m.empty()) return false;
  if (m[0] == KEEP) return true;
  Player& p = players_[id];
  if (m[0] == DATA) {
    if (p.partner >= 0) send(p.partner, m, true);
    return true;
  }
  bool join = m[0] == JOIN;
  if ((!join && m[0] != CREATE && m[0] != QUICK) || p.partner >= 0) return false;
  if (m.size() != (size_t)(2 + CAND_LEN + (join ? CODE_LEN : 0))) return false;
  stopWaiting(id);
  p.version = m[1];
  p.cand.assign(m.begin() + 2, m.begin() + 2 + CAND_LEN);

  if (join) {
    auto r = rooms_.find(std::string(m.end() - CODE_LEN, m.end()));
    if (r == rooms_.end()) { send(id, {ERR, NO_ROOM}); return ++p.misses < 8; }  // no guessing codes
    if (players_[r->second].version != p.version) { send(id, {ERR, VERSION}); return true; }
    pair(r->second, id);
  } else if (m[0] == QUICK) {
    auto q = quick_.find(p.version);
    if (q != quick_.end()) pair(q->second, id);
    else { quick_[p.version] = id; send(id, {WAITING}); }
  } else {
    do {
      p.room.clear();
      for (int i = 0; i < CODE_LEN; i++) p.room += CODE_CHARS[rng_() % std::strlen(CODE_CHARS)];
    } while (rooms_.count(p.room));
    rooms_[p.room] = id;
    Bytes out = {ROOM};
    out.insert(out.end(), p.room.begin(), p.room.end());
    send(id, out);
  }
  return true;
}

void Hub::gone(int id) {
  auto it = players_.find(id);
  if (it == players_.end()) return;
  stopWaiting(id);
  int partner = it->second.partner;
  players_.erase(it);
  auto o = players_.find(partner);
  if (o != players_.end()) { o->second.partner = -1; send(partner, {LEFT}); }
}

size_t Hub::matches() const {
  size_t n = 0;
  for (const auto& p : players_) n += p.second.partner >= 0;
  return n / 2;
}
