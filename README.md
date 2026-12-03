# Ironvow

A 1v1 platform fighter: grab weapons, build up damage, and knock your rival off
the screen. Local, against the CPU, or online with a room code.

## Champions

Stats always add up to 22. Every champion has unique signatures for both weapons.

| Name | Weapons | STR | DEX | DEF | SPD |
|---|---|---|---|---|---|
| Aldric, The Oathsworn | Sword, Greatsword | 5 | 6 | 5 | 6 |
| Hroka, Ashborn Reaver | Axe, Maul | 8 | 5 | 5 | 4 |
| Isolde, Glaive of the Tide | Glaive, Saber | 4 | 7 | 4 | 7 |
| Korvan, The Iron Bastion | Maul, Sword | 7 | 3 | 9 | 3 |
| Sable, Night Raven | Saber, Axe | 5 | 6 | 3 | 8 |
| Eira, Stormbound Blade | Greatsword, Glaive | 6 | 6 | 5 | 5 |

## Battlefields

Ashen Keep, Frostspire, Sunken Temple, Sunscar Mesa (wide, two staggered ledges),
Cinder Forge (narrow slab, hanging grates over the lava falls) and Starfall Isle
(small island, floating crystal platforms far out).

## Build & run

```sh
make                  # builds everything into dist/
./dist/linux/ironvow  # or: make run   (F11 toggles fullscreen)
```

| Output | What |
|---|---|
| `dist/linux/ironvow` | Linux game (system GLFW, OpenGL, OpenSSL) |
| `dist/windows/ironvow.exe` | Windows 10/11 game, single standalone file |
| `dist/linux/ironvow-server` | Matchmaking server, fully static |

Needs a C++17 compiler plus GLFW 3.3+ and OpenSSL dev files; the Windows build
and the static server also need [zig](https://ziglang.org).

Optional flags: `--fullscreen`, `--demo [--stage N] [--chars A B]`, `--host`,
`--join ADDR`, `--server URL`, `--scene title|mode|help|controls|online|select|stage`.

## Online play

Main menu > **Online**:

- **Quick match** pairs you with whoever is looking for a game.
- **Create room / Join room** use a 5-character code to play a friend.
- **Server** picks where your rooms and quick matches run, with its ping. Enter adds your
  own server (`play.example.com` or `192.168.1.5:8791`). Codes for added servers look
  like `HN5Y9@play.example.com`; friends paste the whole thing under Join room.
- **Host on this network / Join by address** work without the server (LAN, VPN).

No port forwarding. Players connect through `wss://brawl.luccie.dev`, switch to a
direct UDP connection when their networks allow it, and fall back to the server
if that connection drops. Rollback netcode; both players need the same version.

### Running the server

`tools/deploy-server.sh` puts the server online at `brawl.luccie.dev` from this
machine, using its own Cloudflare tunnel and user services. Run it again after
changing the server; `tools/deploy-server.sh remove` uninstalls it. To test
locally: `ironvow-server 8791`, then start the games with `--server ws://127.0.0.1:8791`.

## Controls

| Action | Controller | Keyboard P1 | Keyboard P2 |
|---|---|---|---|
| Move / aim | Left stick / D-pad | W A S D | Arrows |
| Jump | A | Space | Num 0 |
| Light attack | X | J | Num 1 |
| Signature / recovery | Y | K | Num 2 |
| Dodge / dash | LT / RT | L | Num 3 |
| Pick up / throw | B / RB | H / I | Num 5 |
| Pause | Start | Esc | Num + |

Rebind everything in **Main menu > Controls**.

- Neutral, side and down are different attacks, on the ground and in the air.
- Heavy in the air is a recovery; down + heavy is a ground pound.
- Dodge with a direction on the ground is a dash; in the air it's a directional dodge.
- Spot dodge in the air, then attack, to use a ground move mid-air (gravity cancel).
- Combos: when a light attack lands, go straight into a different attack, a jump or a
  dodge. Each move works once per combo.
- Jump off walls to regain air jumps. Down + jump drops through platforms.

## Layout

```
src/core    math, colors, input, audio synth
src/gfx     batched 2D GL renderer, stroke font
src/game    fighters, moves, weapon drops, combat rules, AI, match logic
src/net     sessions, rollback, WebSocket client
src/server  matchmaking + relay server
src/render  camera, effects, animation, fighter + stage art, HUD
src/ui      app shell and menu screens
```
