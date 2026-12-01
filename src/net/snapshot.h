// Compact, pointer-free copy of all *gameplay* state (no visuals) for rollback
// and host -> client resync. Plain fixed-width fields so it can go over the wire.
#pragma once
#include <cstdint>

class Game;

struct FighterSnap {
  float x, y, vx, vy, stunKb, stamina, damage, dodgeDx, dodgeDy, dealt;
  int32_t facing, jumps, state, t, stun, stance, stamDelay, invuln, dropT, chain;
  int32_t grabT, grabDir, grabTarget, grabbedBy, platform, stocks;
  int32_t atkId, atkDir, atkWindup, atkActive, atkRecovery, atkPhase;
  int32_t dodgeDir, dodgeDur, dodgeI0, dodgeI1;
  int32_t buf[5];
  int32_t parries, blocks, gbs, kos;
  uint8_t onGround, airDash, fastfall, hasAtk, atkHeavy, atkHit, atkAir, guard, exhausted, dodgeAir, pad[6];
};

struct GameSnap {
  int32_t frame, stop, countdown, fightT, over, slowmo, winner, pad;
  FighterSnap f[2];
};

GameSnap saveSnap(const Game& g);
void loadSnap(Game& g, const GameSnap& s);
uint32_t hashSnap(const GameSnap& s);
