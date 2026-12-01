# Ironvow

A 1v1 stance brawler: platform-fighter movement and ring-outs combined with
directional guard / parry / guard-break dueling.

## Build & run

Requirements: a C++17 compiler, GLFW 3.3+ and the system OpenGL library.

```sh
make
./ironvow            # F11 toggles fullscreen, Esc on the title screen quits
```

Sound is synthesized in-game and streamed to `pw-cat`, `paplay` or `aplay`,
whichever is installed; without one the game runs silently.

### Windows 10 / 11

Cross-compile from Linux with `make windows` (needs [zig](https://ziglang.org) and
`curl`; GLFW is fetched and linked statically). The result is a single
`dist/windows/ironvow.exe` with no DLLs to ship: it only uses OpenGL, winmm and the
Universal C Runtime that come with Windows.

Optional flags: `--fullscreen`, `--demo [--stage N]` (CPU vs CPU),
`--scene title|mode|help|select|stage|fight`, `--ticks N`, `--shot file.ppm`.

## CPU difficulty

Pick it on the *Versus CPU* row of the main menu (left / right):

- **Easy** - slow, hesitant, rarely guards, never parries; good for learning.
- **Medium** - a fair fight once you know the basics.
- **Hard** - fast reads, frequent parries and punishes.
- **Super Hard** - frame-perfect: blocks or parries everything, counters every
  guard break, feints whenever you'd block, and only attacks when it's
  guaranteed. Built to be unbeatable.

## Online play

Main menu > **Online**:

- **Connect by code** (recommended, works across different WiFi / networks):
  each game shows a code (your public + LAN address, found via a public STUN
  server). Swap codes with your friend over any chat, type/paste theirs, and both
  press Enter. The games punch a path through both routers (UDP hole punching) -
  no port forwarding needed on most home, mobile and campus networks.
- **Relay fallback** for networks that block that (strict school/office WiFi,
  client isolation, firewalled VLANs, carrier-grade NAT). Run the standalone relay
  on any machine both players can reach - a cheap VPS, or a home PC with
  **UDP port 47821** forwarded:
  - Linux: `make relay-static`, copy `dist/linux/ironvow-relay` to the server and
    run it (fully static, no libraries needed). `make relay` builds a local one.
  - Windows: run `dist/windows/ironvow-relay.exe` from a terminal (allow it
    through Windows Firewall when asked).

  It prints the exact address to share (found via STUN). Both players enter it
  under *Online > Relay server*, then use *Connect by code* as usual; if no direct
  path is found within ~1.5 s, traffic goes through the relay. The connecting
  screen says where it's stuck (relay not answering / waiting for friend / paired).
  Note: the relay is only used by *Connect by code*.
- **Host on this network / Join by address**: classic direct connect for the same
  LAN, VPN (Tailscale, ZeroTier) or a forwarded UDP port 47820.

Rollback netcode with 2 frames of input delay; best under ~120 ms ping. Linux and
Windows players can play together. Shortcuts: `./ironvow --host`,
`./ironvow --join 192.168.1.20`, `./ironvow --relay [port]`.

## Controls

| Action         | Controller          | Keyboard P1          | Keyboard P2           |
|----------------|---------------------|----------------------|-----------------------|
| Move           | Left stick / D-pad  | A D                  | Arrows                |
| Jump           | A                   | Space                | Num 0                 |
| Light / Heavy  | X / Y               | J / K                | Num 1 / Num 2         |
| Dodge / feint  | B                   | L                    | Num 3                 |
| Guard break    | RB / RT             | I                    | Num 5                 |
| Guard (hold)   | LT / LB             | Left Shift           | Right Shift / Num 4   |
| Stance         | Right stick         | Hold W / S (none = mid) | Up / Down          |
| Pause          | Start               | Esc                  | Num +                 |

These are the defaults. Every action can be rebound per device in
**Main menu > Controls**; bindings are saved to `~/.config/ironvow/controls.cfg`
(Linux) or `%APPDATA%\Ironvow\controls.cfg` (Windows). Menus always accept
Enter / Esc so they stay reachable whatever you bind.

Drop through platforms with down + jump. Heavy pressed in the matching stance
just before an enemy hit lands is a parry.

## Layout

```
src/core    math, colors, input, audio synth
src/gfx     batched 2D GL renderer, stroke font
src/game    fighters, actions, combat rules, AI, match logic
src/render  camera, effects, pose/animation, fighter + stage art, HUD
src/ui      app shell and menu screens
```
