#include "items.h"
#include <cmath>
#include "combat.h"
#include "game.h"

namespace {
constexpr int LIFE = 900, EVERY = 400, MAX_LYING = 3;

Item* freeSlot(Game& g) {
  for (Item& it : g.items) if (it.kind == Item::None) return &it;
  return nullptr;
}

void drop(Game& g, float x) {
  Item* it = freeSlot(g);
  if (!it) return;
  *it = Item();
  it->kind = Item::Falling; it->which = (int32_t)(g.random() & 1); it->life = LIFE;
  it->x = x; it->y = -640; it->vy = 5;
}

void hitWith(Game& g, Item& it) {
  Fighter& f = g.fighters[it.owner];
  Fighter& o = g.fighters[1 - it.owner];
  if (!o.alive() || o.isInvuln() || !overlap({it.x - 20, it.y - 20, 40, 40}, o.hurtbox())) return;
  int dir = it.vx < 0 ? -1 : 1;
  Combat::strike(g, f, o, 5, 5, 0.012f, 40, 22, dir, it.y - f.y, MID, false);
  it.kind = Item::Falling; it.vx = -dir * 3.f; it.vy = -8;
}
}  // namespace

namespace Items {
void update(Game& g) {
  if (g.countdown > 0 || g.over) return;
  const Plat& gr = g.stage.ground;
  int lying = 0;
  for (const Item& it : g.items) lying += it.kind != Item::None;
  if (--g.dropT <= 0) {
    if (g.dropT == 0 && !g.dropped) {  // opening drops: one per player, same distance from each
      drop(g, gr.x + gr.w * 0.36f); drop(g, gr.x + gr.w * 0.64f);
      g.dropped = 1;
    } else if (lying < MAX_LYING) {
      drop(g, gr.x + 60 + (gr.w - 120) * (float)(g.random() % 1000) / 1000.f);
    }
    g.dropT = EVERY;
  }
  for (Item& it : g.items) {
    if (it.kind == Item::None) continue;
    it.t++;
    if (it.kind == Item::Resting) { if (--it.life <= 0) it.kind = Item::None; continue; }
    float py = it.y;
    if (it.kind == Item::Thrown) { it.vy += it.t > 14 ? 0.6f : 0.1f; }
    else if (it.vy < 5) it.vy += 0.6f;
    it.x += it.vx; it.y += it.vy;
    if (it.kind == Item::Thrown) hitWith(g, it);
    for (const Plat& p : g.stage.plats) {
      if (it.vy <= 0 || it.x < p.x || it.x > p.x + p.w || py > p.y - 14 || it.y < p.y - 14) continue;
      it.y = p.y - 14; it.vx = it.vy = 0; it.kind = Item::Resting;
      break;
    }
    if (it.x < g.stage.bl || it.x > g.stage.br || it.y > g.stage.bb) it.kind = Item::None;
  }
}

bool pickUp(Game& g, Fighter& f) {
  for (Item& it : g.items) {
    if (it.kind != Item::Resting && it.kind != Item::Falling) continue;
    if (std::fabs(it.x - f.x) > 58 || it.y < f.y - f.h() - 25 || it.y > f.y + 25) continue;
    f.weapon = f.def->weapons[it.which];
    it.kind = Item::None;
    f.emit(Ev::Pickup);
    return true;
  }
  return false;
}

bool pickOrToss(Game& g, Fighter& f) {
  if (f.weapon == Weapon::Fists) return pickUp(g, f);
  Item* it = freeSlot(g);
  if (!it) return false;
  float dx = f.inp.mx, dy = f.inp.my, m = std::sqrt(dx * dx + dy * dy);
  if (m < 0.3f) { dx = (float)f.facing; dy = 0; m = 1; }
  *it = Item();
  it->kind = Item::Thrown; it->which = f.weapon == f.def->weapons[1]; it->owner = f.idx; it->life = LIFE / 2;
  it->x = f.x; it->y = f.y - f.h() * 0.6f;
  it->vx = dx / m * 19; it->vy = dy / m * 19;
  f.weapon = Weapon::Fists;
  f.tosses++;
  f.emit(Ev::Toss);
  return true;
}
}  // namespace Items
