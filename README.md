# Ironvow

A 1v1 stance brawler: platform-fighter movement and ring-outs combined with
directional guard / parry / guard-break dueling.

## Champions

| # | Name | Weapon | Style |
|---|---|---|---|
| 0 | Aldric, The Oathsworn | Sword | Balanced all-rounder |
| 1 | Hroka, Ashborn Reaver | Axe | Heavy brute, slow stock-ending heavies |
| 2 | Isolde, Glaive of the Tide | Glaive | Agile, longest reach, light frame |
| 3 | Korvan, The Iron Bastion | Maul | Heaviest fighter, hardest-hitting heavies, slowest |
| 4 | Sable, Night Raven | Saber | Fastest mover, three jumps, very light (easy to launch) |
| 5 | Eira, Stormbound Blade | Greatsword | Long reach with solid weight and damage |

## Battlefields

Ashen Keep, Frostspire, Sunken Temple, Sunscar Mesa (wide, two staggered ledges),
Cinder Forge (narrow slab, hanging grates over the lava falls) and Starfall Isle
(small island, floating crystal platforms far out).

## Build & run

```sh
make                  # builds all four binaries into dist/
./dist/linux/ironvow  # or: make run   (F11 toggles fullscreen)
```

| Output | What |
|---|---|
| `dist/linux/ironvow` | Linux game (uses the system GLFW + OpenGL) |
| `dist/linux/ironvow-relay` | Linux relay server, fully static (any x86-64 Linux) |
| `dist/windows/ironvow.exe` | Windows 10/11 game, single standalone file |
| `dist/windows/ironvow-relay.exe` | Windows relay server (console) |

Requirements: a C++17 compiler and GLFW 3.3+ dev files for the Linux game, plus
[zig](https://ziglang.org) and `curl` for the Windows builds and the static relay
(GLFW for Windows is fetched and linked statically on first build). Without zig,
`make` still builds the Linux game and a regular Linux relay. Sub-targets:
`make linux`, `make windows`, `make run`, `make clean`.

Sound is synthesized in-game: on Linux it streams to `pw-cat`, `paplay` or `aplay`
(whichever is installed); on Windows it uses the built-in waveOut API.

Optional flags: `--fullscreen`, `--demo [--stage N] [--chars A B]` (CPU vs CPU),
`--scene title|mode|help|controls|online|code|select|stage|fight`, `--host`,
`--join ADDR`, `--relay [PORT]`.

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
  - Linux: copy `dist/linux/ironvow-relay` (built by `make`) to the server and
    run it - it's fully static, no libraries needed.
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
Windows players can play together. Shortcuts: `./dist/linux/ironvow --host`,
`./dist/linux/ironvow --join 192.168.1.20`, `./dist/linux/ironvow-relay [port]`.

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
