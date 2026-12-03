#include "snapshot.h"

GameSnap saveSnap(const Game& g) { return {g, {g.fighters[0], g.fighters[1]}}; }

void loadSnap(Game& g, const GameSnap& s) {
  static_cast<GameState&>(g) = s.g;
  for (int i = 0; i < 2; i++) static_cast<FighterState&>(g.fighters[i]) = s.f[i];
}

uint32_t hashSnap(const GameSnap& s) {  // FNV-1a
  const uint8_t* p = (const uint8_t*)&s;
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < sizeof s; i++) { h ^= p[i]; h *= 16777619u; }
  return h;
}

// Everything used as an array index must be in range.
bool validSnap(const GameSnap& s) {
  auto in = [](int v, int lo, int hi) { return v >= lo && v < hi; };
  if (!in(s.g.winner, -1, 2)) return false;
  for (const Item& it : s.g.items)
    if (!in(it.kind, 0, 4) || !in(it.which, 0, 2) || !in(it.owner, 0, 2)) return false;
  for (const FighterState& f : s.f)
    if (!in(f.atk.slot, 0, NSLOTS) || !in((int)f.weapon, 0, NWEAPONS) || !in((int)f.state, 0, 5) || !in(f.plat, -1, 4)) return false;
  return true;
}
