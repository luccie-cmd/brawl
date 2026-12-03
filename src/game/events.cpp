// Game event hub: turns gameplay events into particles, sound and popup text.
#include <cmath>
#include "../core/audio.h"
#include "combat.h"
#include "game.h"

namespace {
Col c255(int r, int g, int b) { return rgb255((float)r, (float)g, (float)b); }
}

void Game::event(Ev e, Fighter& f, const EvData& d) {
  if (quiet) return;
  float cx = f.x, cy = f.y - f.h() * 0.55f, top = f.y - f.h() - 58;
  switch (e) {
    case Ev::Jump:
      Audio::jump();
      if (d.ground) fx.dust(f.x, f.y, 6);
      else fx.ring(f.x, f.y - 4, WHITE, 6, 34, 14, 2);
      break;
    case Ev::Land:
      Audio::land();
      fx.dust(f.x, f.y, 4 + std::min(6, (int)d.v));
      break;
    case Ev::GroundBounce: fx.dust(f.x, f.y, 12); fx.addShake(5); Audio::land(); break;
    case Ev::Swing: Audio::swing(d.heavy); break;
    case Ev::Dodge:
      Audio::dodge();
      if (!d.air) fx.dust(f.x, f.y, 6, (float)-f.facing);
      else fx.ring(cx, cy, f.team, 8, 46, 14, 2);
      break;
    case Ev::Hit: {
      Col col = d.heavy ? c255(255, 170, 60) : c255(255, 235, 200);
      fx.sparks(d.x, d.y, (float)d.att->facing, d.heavy ? 28 : 14, col, d.heavy ? 15.f : 9.f);
      fx.ring(d.x, d.y, col, 8, d.heavy ? 95.f : 52.f, 16, d.heavy ? 6.f : 3.f);
      fx.slash(d.x, d.y, d.dir, d.att->facing, d.heavy);
      fx.addShake(std::fmin(20.f, 2 + d.kb * 0.6f));
      if (d.kb > 16) fx.flashScreen(0.2f);
      if (d.kb >= Combat::LAUNCH_KB) {  // launching hit: big impact burst
        fx.ring(d.x, d.y, WHITE, 20, 120 + d.kb * 3, 24, 9);
        fx.burst(d.x, d.y, 30, col, 10 + d.kb * 0.3f);
        fx.flashScreen(std::fmin(0.45f, 0.15f + d.kb * 0.006f));
      }
      Audio::hit(d.kb);
      break;
    }
    case Ev::WallJump: Audio::jump(); fx.dust(f.x - f.facing * 18, cy, 6, (float)f.facing); break;
    case Ev::Dash: Audio::dodge(); fx.dust(f.x, f.y, 8, (float)-f.facing); break;
    case Ev::Pickup:
      Audio::pickup();
      fx.ring(cx, cy, hex(0xffd76a), 6, 60, 16, 4);
      fx.text(f.x, top + 20, weaponName(f.weapon), hex(0xffe6a8), 20);
      break;
    case Ev::Toss: Audio::swing(false); break;
    case Ev::Respawn:
      fx.ring(f.x, f.y - f.h() / 2, f.team, 10, 130, 30, 5);
      fx.burst(f.x, f.y - f.h() / 2, 24, f.team, 7);
      break;
    case Ev::KO: {
      float hw = cam.W / 2 / cam.z, hh = cam.H / 2 / cam.z;
      float x = clampf(f.x, std::fmax(stage.bl, cam.x - hw + 30), std::fmin(stage.br, cam.x + hw - 30));
      float y = clampf(f.y - f.h() / 2, cam.y - hh + 30, cam.y + hh - 30);
      fx.koBlast(x, y, std::atan2(-150 - y, -x), f.team);
      fx.flashScreen(0.5f);
      fx.addShake(26);
      Audio::ko();
      break;
    }
    default: break;
  }
}
