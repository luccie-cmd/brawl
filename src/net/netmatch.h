// Rollback netcode driver for one online match.
//
// Both peers run the same deterministic simulation and exchange only inputs
// (with a small input delay that grows with the ping). Missing remote inputs are predicted; when the real
// input arrives and differs, the game rewinds to that frame and re-simulates
// silently. The client sends periodic state checksums; on a mismatch (e.g. tiny
// libm differences between platforms) the host replies with its authoritative
// state, which the client adopts and re-simulates from.
#pragma once
#include <climits>
#include "../game/game.h"
#include "packet.h"
#include "snapshot.h"

class Session;

class NetMatch {
 public:
  static constexpr int RING = 128;     // frames of input / snapshot history
  static constexpr int MAX_PRED = 10;  // max frames we run ahead of confirmed remote input

  NetMatch(Session& s, Game& g, int localSide);
  void tick(const Intent& local);      // once per 60 Hz tick
  void onPacket(uint8_t type, Reader& r);

  int localSide;
  int delay;  // local input delay in frames, chosen from the ping (each side has its own)
  int stallTicks = 0, rollbacks = 0, resyncs = 0;
  int frame() const { return cur_; }
  int confirmed() const { return remoteContig_; }
  // Hash of the stored state at the start of frame f (0 if no longer in history).
  uint32_t hashAt(int f) const { return f >= 0 && snapFrame_[f % RING] == f ? hashSnap(snaps_[f % RING]) : 0u; }

 private:
  Session& s_;
  Game& g_;
  NetInput in_[2][RING];
  int inFrame_[2][RING];
  NetInput usedRemote_[RING];
  GameSnap snaps_[RING];
  int snapFrame_[RING];
  int cur_ = 0, remoteContig_ = -1, remoteAck_ = -1, remoteFrame_ = 0, localLatest_ = -1;
  int rollbackFrom_ = INT_MAX, ticks_ = 0, lastSnapSent_ = -1000;
  uint8_t accum_ = 0;

  int remote() const { return 1 - localSide; }
  bool has(int side, int f) const { return f >= 0 && inFrame_[side][f % RING] == f; }
  void setInput(int side, int f, NetInput v) { in_[side][f % RING] = v; inFrame_[side][f % RING] = f; }
  NetInput remoteFor(int f) const;
  void simFrame(int f, bool quiet);
  void send();
  int confirmedCheckFrame() const;
};
