#include "netmatch.h"
#include <algorithm>
#include "session.h"

NetMatch::NetMatch(Session& s, Game& g, int side) : localSide(side), s_(s), g_(g) {
  delay = s.pingMs < 60 ? 2 : s.pingMs < 110 ? 3 : s.pingMs < 170 ? 4 : 5;
  for (int k = 0; k < 2; k++) for (int i = 0; i < RING; i++) inFrame_[k][i] = -1;
  for (int i = 0; i < RING; i++) snapFrame_[i] = -1;
  for (int f = 0; f < delay; f++) setInput(localSide, f, NetInput());  // first frames are idle
  localLatest_ = delay - 1;
}

NetInput NetMatch::remoteFor(int f) const {
  if (has(remote(), f)) return in_[remote()][f % RING];
  if (has(remote(), remoteContig_)) return in_[remote()][remoteContig_ % RING].held();  // repeat held buttons
  return NetInput();
}

void NetMatch::simFrame(int f, bool quiet) {
  snaps_[f % RING] = saveSnap(g_);  // state at the start of frame f
  snapFrame_[f % RING] = f;
  NetInput r = remoteFor(f);
  usedRemote_[f % RING] = r;
  NetInput l = has(localSide, f) ? in_[localSide][f % RING] : NetInput();
  Intent ins[2];
  ins[localSide] = l.unpack();
  ins[remote()] = r.unpack();
  g_.quiet = quiet;
  g_.step(ins);
  g_.quiet = false;
}

void NetMatch::tick(const Intent& local) {
  ticks_++;
  // 1. Record local input for frame cur+delay. Button presses made while stalled
  //    are accumulated so they are never dropped.
  NetInput li = NetInput::pack(local);
  accum_ |= li.bits & NetInput::EDGES;
  int f = cur_ + delay;
  if (f > localLatest_) {
    li.bits |= accum_;
    accum_ = 0;
    setInput(localSide, f, li);
    localLatest_ = f;
  }

  // 2. Roll back and silently re-simulate if a prediction turned out wrong.
  if (rollbackFrom_ < cur_) {
    int from = std::max(rollbackFrom_, cur_ - RING + 2);
    if (snapFrame_[from % RING] == from) {
      loadSnap(g_, snaps_[from % RING]);
      for (int fr = from; fr < cur_; fr++) simFrame(fr, true);
      rollbacks++;
    }
  }
  rollbackFrom_ = INT_MAX;

  // 3. Advance, unless we're too far ahead of the remote player.
  bool wait = cur_ - remoteContig_ > MAX_PRED;
  int lead = cur_ - (remoteFrame_ + s_.pingMs / 34);
  if (!wait && lead > 3 && ticks_ % 4 == 0) wait = true;  // gentle time sync
  if (wait) {
    stallTicks++;
  } else {
    stallTicks = 0;
    simFrame(cur_, false);
    cur_++;
  }
  send();
}

int NetMatch::confirmedCheckFrame() const {
  int cf = std::min(remoteContig_ + 1, cur_ - 1);
  cf -= cf % 10;
  if (cf <= 0 || cf >= rollbackFrom_ || snapFrame_[cf % RING] != cf) return -1;
  return cf;
}

void NetMatch::send() {
  Writer w;
  w.put<int32_t>(cur_);
  w.put<int32_t>(remoteContig_);
  int start = std::max({remoteAck_ + 1, localLatest_ - 40, 0});
  int count = std::max(0, localLatest_ - start + 1);
  w.put<int32_t>(start);
  w.put<uint8_t>((uint8_t)count);
  for (int i = 0; i < count; i++) {
    const NetInput& v = in_[localSide][(start + i) % RING];
    w.put<int8_t>(v.mx); w.put<int8_t>(v.my); w.put<uint8_t>(v.bits);
  }
  int cf = s_.isHost ? -1 : confirmedCheckFrame();
  w.put<int32_t>(cf);
  w.put<uint32_t>(cf >= 0 ? hashSnap(snaps_[cf % RING]) : 0u);
  s_.send(Pkt::INPUT, w);
}

void NetMatch::onPacket(uint8_t type, Reader& r) {
  if (type == Pkt::SNAP) {  // client: adopt the host's authoritative state
    int f = r.get<int32_t>();
    GameSnap snap;
    if (s_.isHost || !r.bytes(&snap, sizeof snap) || !validSnap(snap) || f < cur_ - RING + 2 || f > cur_) return;
    resyncs++;
    if (f == cur_) { loadSnap(g_, snap); return; }
    snaps_[f % RING] = snap;
    snapFrame_[f % RING] = f;
    rollbackFrom_ = std::min(rollbackFrom_, f);
    return;
  }
  int theirFrame = r.get<int32_t>(), ack = r.get<int32_t>(), start = r.get<int32_t>();
  int count = r.get<uint8_t>();
  if (!r.ok) return;
  remoteFrame_ = std::max(remoteFrame_, theirFrame);
  remoteAck_ = std::max(remoteAck_, std::min(ack, localLatest_));
  for (int i = 0; i < count; i++) {
    NetInput v;
    v.mx = r.get<int8_t>(); v.my = r.get<int8_t>(); v.bits = r.get<uint8_t>();
    int fr = start + i;
    if (!r.ok || fr < cur_ - RING + 2 || fr > cur_ + RING / 2 || has(remote(), fr)) continue;
    setInput(remote(), fr, v);
    if (fr < cur_ && usedRemote_[fr % RING] != v) rollbackFrom_ = std::min(rollbackFrom_, fr);
  }
  while (has(remote(), remoteContig_ + 1)) remoteContig_++;

  int cf = r.get<int32_t>();
  uint32_t theirHash = r.get<uint32_t>();
  if (!r.ok || !s_.isHost || cf < 0) return;
  // Host: compare the client's checksum against our own confirmed state.
  bool confirmed = cf <= remoteContig_ + 1 && cf < cur_ && cf < rollbackFrom_ && snapFrame_[cf % RING] == cf;
  if (confirmed && hashSnap(snaps_[cf % RING]) != theirHash && ticks_ - lastSnapSent_ > 20) {
    Writer w;
    w.put<int32_t>(cf);
    w.bytes(&snaps_[cf % RING], sizeof(GameSnap));
    s_.send(Pkt::SNAP, w);
    lastSnapSent_ = ticks_;
    resyncs++;
  }
}
