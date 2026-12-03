#include "item_render.h"
#include <cmath>
#include "../game/game.h"
#include "../gfx/draw.h"
#include "weapons.h"

namespace ItemRender {
void draw(const Game& g) {
  for (const Item& it : g.items) {
    if (it.kind == Item::None) continue;
    if (it.kind == Item::Thrown) {  // keeps the thrower's own weapon art
      const CharDef& d = *g.fighters[it.owner].def;
      D::save();
      D::translate(it.x, it.y);
      D::rotate(it.t * 0.5f * (it.vx < 0 ? -1.f : 1.f));
      D::translate(-Weapons::len(d.weapons[it.which]) * 0.4f, 0);
      Weapons::draw(d.weapons[it.which], d, false);
      D::restore();
      continue;
    }
    if (it.kind == Item::Resting && it.life < 120 && ((it.life >> 3) & 1)) continue;  // about to vanish
    Col gold = hex(0xffc94a);
    float y = it.y + std::sin(it.t * 0.07f) * 3 - 6;
    D::save();
    D::additive(true);
    D::radial(it.x, y, 46, withA(gold, 0.45f), withA(gold, 0));
    if (it.kind == Item::Falling) D::rectV(it.x - 5, y - 150, 10, 150, withA(gold, 0), withA(gold, 0.4f));
    D::restore();
    D::save();
    D::translate(it.x, y);
    D::circle(0, 0, 18, rgb255(16, 10, 22, 0.9f));
    D::arc(0, 0, 18, 0, TAU, 3, gold);
    for (float r : {-0.8f, -2.34f}) {  // crossed blades
      D::save();
      D::rotate(r);
      D::line(-11, 0, 12, 0, 3.5f, hex(0xe8eef5));
      D::line(-5, -4, -5, 4, 2.5f, gold);
      D::restore();
    }
    D::restore();
  }
}
}  // namespace ItemRender
