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
