// Plain copy of all *gameplay* state (no visuals) for rollback and host -> client
// resync. FighterState / GameState contain only 4-byte fields, so no padding.
#pragma once
#include <type_traits>
#include "../game/game.h"

struct GameSnap {
  GameState g;
  FighterState f[2];
};
static_assert(std::is_trivially_copyable<GameSnap>::value, "snapshots are copied as bytes");

GameSnap saveSnap(const Game& g);
void loadSnap(Game& g, const GameSnap& s);
uint32_t hashSnap(const GameSnap& s);
bool validSnap(const GameSnap& s);  // sanity check for snapshots from the network
