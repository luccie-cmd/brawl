#include "snapshot.h"
#include <cstring>
#include "../game/game.h"

namespace {
int indexOf(const Game& g, const Fighter* f) {
  for (size_t i = 0; i < g.fighters.size(); i++) if (&g.fighters[i] == f) return (int)i;
  return -1;
}

FighterSnap saveF(const Game& g, const Fighter& f) {
  FighterSnap s;
  std::memset(&s, 0, sizeof s);  // zero padding so hashes are stable
  s.x = f.x; s.y = f.y; s.vx = f.vx; s.vy = f.vy; s.stunKb = f.stunKb; s.stamina = f.stamina;
  s.damage = f.damage; s.dodgeDx = f.dodge.dx; s.dodgeDy = f.dodge.dy; s.dealt = f.stats.dealt;
  s.facing = f.facing; s.jumps = f.jumps; s.state = (int32_t)f.state; s.t = f.t; s.stun = f.stun;
  s.stance = f.stance; s.stamDelay = f.stamDelay; s.invuln = f.invuln; s.dropT = f.dropT; s.chain = f.chain;
  s.grabT = f.grabT; s.grabDir = f.grabDir; s.grabTarget = indexOf(g, f.grabTarget); s.grabbedBy = indexOf(g, f.grabbedBy);
  s.platform = -1;
  for (size_t i = 0; i < g.stage.plats.size(); i++) if (&g.stage.plats[i] == f.platform) s.platform = (int32_t)i;
  s.stocks = f.stocks;
  s.atkId = f.atk.id; s.atkDir = f.atk.dir; s.atkWindup = f.atk.windup; s.atkActive = f.atk.active;
  s.atkRecovery = f.atk.recovery; s.atkPhase = f.atk.phase;
  s.dodgeDir = f.dodge.dir; s.dodgeDur = f.dodge.dur; s.dodgeI0 = f.dodge.i0; s.dodgeI1 = f.dodge.i1;
  for (int i = 0; i < 5; i++) s.buf[i] = f.buf[i];
  s.parries = f.stats.parries; s.blocks = f.stats.blocks; s.gbs = f.stats.gbs; s.kos = f.stats.kos;
  s.onGround = f.onGround; s.airDash = f.airDash; s.fastfall = f.fastfall; s.hasAtk = f.hasAtk;
  s.atkHeavy = f.atk.heavy; s.atkHit = f.atk.hit; s.atkAir = f.atk.air; s.guard = f.guard;
  s.exhausted = f.exhausted; s.dodgeAir = f.dodge.air;
  return s;
}

void loadF(Game& g, Fighter& f, const FighterSnap& s) {
  auto ptr = [&](int32_t i) -> Fighter* { return i >= 0 && i < (int)g.fighters.size() ? &g.fighters[i] : nullptr; };
  f.x = s.x; f.y = s.y; f.vx = s.vx; f.vy = s.vy; f.stunKb = s.stunKb; f.stamina = s.stamina;
  f.damage = s.damage; f.dodge.dx = s.dodgeDx; f.dodge.dy = s.dodgeDy; f.stats.dealt = s.dealt;
  f.facing = s.facing; f.jumps = s.jumps; f.state = (St)s.state; f.t = s.t; f.stun = s.stun;
  f.stance = s.stance; f.stamDelay = s.stamDelay; f.invuln = s.invuln; f.dropT = s.dropT; f.chain = s.chain;
  f.grabT = s.grabT; f.grabDir = s.grabDir; f.grabTarget = ptr(s.grabTarget); f.grabbedBy = ptr(s.grabbedBy);
  f.platform = s.platform >= 0 && s.platform < (int)g.stage.plats.size() ? &g.stage.plats[s.platform] : nullptr;
  f.stocks = s.stocks;
  f.atk.id = s.atkId; f.atk.dir = s.atkDir; f.atk.windup = s.atkWindup; f.atk.active = s.atkActive;
  f.atk.recovery = s.atkRecovery; f.atk.phase = s.atkPhase;
  f.atk.heavy = s.atkHeavy; f.atk.hit = s.atkHit; f.atk.air = s.atkAir;
  f.atk.data = s.atkHeavy ? &f.def->heavy : &f.def->light;
  f.dodge.dir = s.dodgeDir; f.dodge.dur = s.dodgeDur; f.dodge.i0 = s.dodgeI0; f.dodge.i1 = s.dodgeI1;
  f.dodge.air = s.dodgeAir;
  for (int i = 0; i < 5; i++) f.buf[i] = s.buf[i];
  f.stats.parries = s.parries; f.stats.blocks = s.blocks; f.stats.gbs = s.gbs; f.stats.kos = s.kos;
  f.onGround = s.onGround; f.airDash = s.airDash; f.fastfall = s.fastfall; f.hasAtk = s.hasAtk;
  f.guard = s.guard; f.exhausted = s.exhausted;
}
}  // namespace

GameSnap saveSnap(const Game& g) {
  GameSnap s;
  std::memset(&s, 0, sizeof s);
  s.frame = g.frame; s.stop = g.stop; s.countdown = g.countdown; s.fightT = g.fightT;
  s.over = g.over; s.slowmo = g.slowmo; s.winner = indexOf(g, g.winner);
  for (int i = 0; i < 2; i++) s.f[i] = saveF(g, g.fighters[i]);
  return s;
}

void loadSnap(Game& g, const GameSnap& s) {
  g.frame = s.frame; g.stop = s.stop; g.countdown = s.countdown; g.fightT = s.fightT;
  g.over = s.over; g.slowmo = s.slowmo;
  g.winner = s.winner >= 0 && s.winner < (int)g.fighters.size() ? &g.fighters[s.winner] : nullptr;
  for (int i = 0; i < 2; i++) loadF(g, g.fighters[i], s.f[i]);
}

uint32_t hashSnap(const GameSnap& snap) {
  // FNV-1a over the raw bytes (padding is zeroed on save). Attack ids come from a
  // process-wide counter (only used by visuals / CPU AI), so they're excluded.
  GameSnap s = snap;
  for (auto& f : s.f) f.atkId = 0;
  const uint8_t* p = (const uint8_t*)&s;
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < sizeof s; i++) { h ^= p[i]; h *= 16777619u; }
  return h;
}
