// Character select: each player picks with their own device; P2 joins by pressing confirm.
#include <cmath>
#include "../core/audio.h"
#include "../core/input.h"
#include "../render/fighter_render.h"
#include "screens.h"
#include "widgets.h"

namespace {
const Col TEAM[2] = {hex(0xff4d5e), hex(0x3fa9ff)};

Fighter makePreview(int c, int slot) {
  Fighter f(&CHARS[c], slot, 0, 0, TEAM[slot], "", 3);
  f.onGround = 1; f.weapon = CHARS[c].weapons[0];
  f.facing = slot == 0 ? 1 : -1;
  FR::tick(f);
  return f;
}
}  // namespace

void SelectScreen::enter(App& app) {
  bool cpu = app.mode == 0;
  int c0 = hasPrev ? slots[0].cursor : 0, c1 = hasPrev ? slots[1].cursor : 1;
  slots[0] = {app.owner, c0, false, false};
  slots[1] = {-1, c1, false, cpu};
  hasPrev = true;
  cards.clear(); big.clear();
  for (int i = 0; i < NCHARS; i++) cards.push_back(makePreview(i, 0));
  big.push_back(makePreview(c0, 0));
  big.push_back(makePreview(c1, 1));
  t = 0;
}

void SelectScreen::setCursor(int i, int c) {
  slots[i].cursor = (c + NCHARS) % NCHARS;
  big[i] = makePreview(slots[i].cursor, i);
  Audio::ui();
}

bool SelectScreen::controlSlot(int i, int dev) {
  Slot& s = slots[i];
  if (!s.locked) {
    if (In::nav(dev, In::L)) setCursor(i, s.cursor - 1);
    if (In::nav(dev, In::R)) setCursor(i, s.cursor + 1);
    if (In::pressed(dev, In::CONFIRM)) { s.locked = true; Audio::confirm(); return true; }
  } else if (In::pressed(dev, In::BACK)) {
    s.locked = false; Audio::back(); return true;
  }
  return false;
}

void SelectScreen::commit(App& app) {
  app.cfg.players[0] = {slots[0].cursor, slots[0].device, false};
  app.cfg.players[1] = {slots[1].cursor, slots[1].cpu ? -1 : slots[1].device, slots[1].cpu};
}

void SelectScreen::update(App& app) {
  t++;
  for (Fighter& f : cards) { f.anim.t++; FR::tick(f); }
  for (Fighter& f : big) { f.anim.t++; FR::tick(f); }
  if (t % 70 == 0) for (Fighter& f : big) f.weapon = f.def->weapons[f.weapon == f.def->weapons[0]];

  Slot& a = slots[0];
  Slot& b = slots[1];
  if (a.locked && b.locked) {
    int devs[2] = {a.device, b.cpu ? -1 : b.device};
    for (int d : devs) {
      if (d < 0) continue;
      if (In::pressed(d, In::CONFIRM)) { Audio::confirm(); commit(app); app.go(ScreenId::StageSel); return; }
      if (In::pressed(d, In::BACK)) { Audio::back(); (b.cpu || d != a.device ? b : a).locked = false; return; }
    }
    return;
  }
  if (!a.locked) {
    if (In::pressed(a.device, In::BACK)) { Audio::back(); app.go(ScreenId::Mode); return; }
    controlSlot(0, a.device);
    return;
  }
  if (b.cpu) {  // P1 also picks the CPU's champion
    if (!b.locked && In::pressed(a.device, In::BACK)) { a.locked = false; Audio::back(); return; }
    controlSlot(1, a.device);
    return;
  }
  if (b.device < 0) {
    for (int id : In::active()) {
      if (id != a.device && In::pressed(id, In::CONFIRM)) { b.device = id; Audio::confirm(); return; }
    }
    if (In::pressed(a.device, In::BACK)) { a.locked = false; Audio::back(); }
    return;
  }
  if (!b.locked && In::pressed(b.device, In::BACK)) { b.device = -1; Audio::back(); return; }
  controlSlot(1, b.device);
  if (In::pressed(a.device, In::BACK)) { a.locked = false; Audio::back(); }
}

void SelectScreen::drawCard(int i, float x, float y, float w, float h, float s) {
  const CharDef& def = CHARS[i];
  int last = -1;
  for (int k = 0; k < 2; k++) if (slots[k].cursor == i && (k == 0 || slots[1].cpu || slots[1].device >= 0)) last = k;
  UI::panel(x, y, w, h, last >= 0 ? TEAM[last] : withA(WHITE, 0.1f), 18 * s);
  D::radial(x + w / 2, y + h * 0.5f, w * 0.7f, withA(hex(def.cloth), 0.5f), withA(hex(def.cloth), 0));
  D::scissor(x, y, w, h);
  FR::preview(cards[i], x + w * 0.4f, y + h * 0.66f, 1.1f * s);
  D::noScissor();
  UI::text(def.name, x + w / 2, y + h * 0.76f, 28 * s, WHITE, CENTER, 0.15f);
  UI::text(def.title, x + w / 2, y + h * 0.83f, 13 * s, hex(def.trim), CENTER, 0.13f);
  const char* lbl[4] = {"MIGHT", "TEMPO", "PLATE", "PACE"};
  int val[4] = {def.str, def.dex, def.def, def.spd};
  for (int j = 0; j < 4; j++) {
    float sx = x + 16 * s + j * ((w - 32 * s) / 4), sy = y + h * 0.9f, bw = 38 * s;
    UI::text(lbl[j], sx, sy, 11 * s, withA(WHITE, 0.5f), LEFT, 0.14f);
    D::rect(sx, sy + 10 * s, bw, 5 * s, withA(WHITE, 0.12f));
    D::rect(sx, sy + 10 * s, bw * val[j] / 10.f, 5 * s, hex(def.trim));
  }
  for (int k = 0; k < 2; k++) {
    if (slots[k].cursor != i || !(k == 0 || slots[1].cpu || slots[1].device >= 0)) continue;
    float tx = k == 0 ? x + 14 * s : x + w - 54 * s;
    D::roundRect(tx, y - 14 * s, 40 * s, 26 * s, 6 * s, Paint(TEAM[k]));
    UI::text(slots[k].cpu ? "CPU" : k == 0 ? "P1" : "P2", tx + 20 * s, y - s, 15 * s, hex(0x0b0710), CENTER, 0.16f);
  }
}

void SelectScreen::drawSlot(int i, const View& v, float s) {
  const Slot& sl = slots[i];
  float pw = 520 * s, ph = 220 * s, x = i == 0 ? v.x + 40 * s : v.x + v.w - pw - 40 * s, y = v.y + v.h - ph - 60 * s;
  UI::panel(x, y, pw, ph, sl.locked ? TEAM[i] : withA(WHITE, 0.1f), 18 * s);
  const CharDef& def = CHARS[sl.cursor];
  bool joined = sl.cpu || sl.device >= 0;
  if (joined) {
    float clip = 218 * s;  // keep long weapons out of the text
    D::scissor(i == 0 ? x : x + pw - clip, y, clip, ph);
    FR::preview(big[i], i == 0 ? x + 110 * s : x + pw - 110 * s, y + ph - 18 * s, 1.55f * s);
    D::noScissor();
  }
  float tx = i == 0 ? x + 230 * s : x + 24 * s;
  UI::text(sl.cpu ? "CPU" : i == 0 ? "PLAYER 1" : "PLAYER 2", tx, y + 32 * s, 18 * s, TEAM[i], LEFT, 0.16f);
  if (!joined) {
    float al = 0.5f + 0.5f * std::fabs(std::sin(t * 0.07f));
    UI::text("PRESS A / NUM 0", tx, y + 92 * s, 28 * s, withA(WHITE, al), LEFT, 0.15f);
    UI::text("TO JOIN", tx, y + 130 * s, 20 * s, withA(WHITE, 0.6f), LEFT, 0.14f);
    return;
  }
  UI::text(def.name, tx, y + 68 * s, 36 * s, WHITE, LEFT, 0.15f);
  UI::text(def.desc, tx, y + 122 * s, 12 * s, withA(WHITE, 0.7f), LEFT, 0.12f);
  UI::text(std::string(weaponName(def.weapons[0])) + " + " + weaponName(def.weapons[1]), tx, y + 100 * s, 13 * s, hex(def.trim), LEFT, 0.14f);
  UI::text(sl.cpu ? "CHOSEN BY PLAYER 1" : In::label(sl.device), tx, y + 146 * s, 12 * s, withA(WHITE, 0.45f), LEFT, 0.13f);
  UI::text(sl.locked ? "READY" : "SELECTING...", tx, y + 184 * s, 22 * s, sl.locked ? hex(0x7dffa0) : withA(WHITE, 0.6f), LEFT, 0.15f);
}

void SelectScreen::draw(App& app, const View& v) {
  UI::backdrop(app, v, 0);
  float s = std::fmin(v.w / 1600.f, v.h / 900.f), cx = v.x + v.w / 2;
  UI::title("CHOOSE YOUR CHAMPION", cx, v.y + v.h * 0.08f, 54 * s, 4 * s);
  // Cards shrink (contents included) so the whole roster fits in a row.
  float k = std::fmin(1.f, (1540 - (NCHARS - 1) * 16) / (NCHARS * 212.f)), cs = s * k;
  float cw = 212 * cs, ch = 330 * cs, gap = 16 * s;
  float x0 = cx - (NCHARS * cw + (NCHARS - 1) * gap) / 2, y0 = v.y + v.h * 0.15f;
  for (int i = 0; i < NCHARS; i++) drawCard(i, x0 + i * (cw + gap), y0, cw, ch, cs);
  for (int i = 0; i < 2; i++) drawSlot(i, v, s);
  if (slots[0].locked && slots[1].locked) {
    float al = 0.5f + 0.5f * std::fabs(std::sin(t * 0.08f));
    UI::text(std::string("PRESS ") + In::confirmHint(slots[0].device) + " TO CHOOSE A BATTLEFIELD", cx, v.y + v.h * 0.6f,
             26 * s, rgb255(255, 230, 170, al), CENTER, 0.15f);
  }
  UI::hint("< > CHOOSE     A / ENTER LOCK IN     B / ESC BACK", v);
}
