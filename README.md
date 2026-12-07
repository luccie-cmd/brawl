# Ironvow

A 1v1 duelling platform fighter: read your rival's attacks, guard, parry and break
their guard, then knock them off the screen. Local, against the CPU, or online with a room code.

## Champions

Every champion carries two weapons and has unique vow strikes for both.

| Name | Weapons | Might | Tempo | Plate | Pace |
|---|---|---|---|---|---|
| Aldric, The Oathsworn | Sword, Greatsword | 5 | 6 | 5 | 6 |
| Hroka, Ashborn Reaver | Axe, Maul | 8 | 5 | 5 | 4 |
| Isolde, Glaive of the Tide | Glaive, Saber | 4 | 7 | 4 | 7 |
| Korvan, The Iron Bastion | Maul, Sword | 7 | 5 | 8 | 4 |
| Sable, Night Raven | Saber, Axe | 5 | 5 | 3 | 8 |
| Eira, Stormbound Blade | Greatsword, Glaive | 6 | 6 | 6 | 6 |
| Okaru, The Sun-Maned King | Maul, Glaive | 7 | 5 | 6 | 4 |
| Vespera, The Gilded Dawn | Sword, Glaive | 5 | 6 | 4 | 7 |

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
| `dist/android/ironvow.apk` | Android 8+ game (`make android`) |

Needs a C++17 compiler plus GLFW 3.3+ and OpenSSL dev files; the Windows build
and the static server also need [zig](https://ziglang.org).

`make android` builds the APK without Gradle. The first run installs the Android
SDK + NDK into `~/Android/Sdk` (or `$ANDROID_HOME`, ~2.5 GB, needs Java 17+) and
builds OpenSSL for each ABI; later runs are incremental. It signs with the standard
debug key; set `ANDROID_KEYSTORE`, `ANDROID_KEY_ALIAS` and `ANDROID_KEYSTORE_PASS`
to use your own. Install with `adb install -r dist/android/ironvow.apk`.

Optional flags: `--fullscreen`, `--demo [--stage N] [--chars A B]`, `--host`,
`--join ADDR`, `--server URL`, `--scene title|mode|help|controls|online|select|stage`.

## Online play

Main menu > **Online**:

- **Quick match** pairs you with whoever is looking for a game.
- **Create room / Join room** use a 5-character code to play a friend.
- **Host on this network / Join by address** work without the server (LAN, VPN).

Quick matches get a random map each time. In a room, the host picks the map: up / down to the map row, then left / right.

No port forwarding. Players connect through `wss://brawl.luccie.dev` (over HTTP/2:
an event stream down and POSTs up, since Cloudflare carries WebSockets only over
HTTP/1.1; plain `ws://` servers still get a WebSocket), switch to a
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
| Vow strike / rising strike / parry | Y | K | Num 2 |
| Dodge / dash / feint | B | L | Num 3 |
| Guard (hold) | LB / LT | Left Shift | Right Shift / Num 4 |
| Grapple (with down: swap weapon) | RB / RT | I / H | Num 5 |
| Pause | Start | Esc | Num + |

Rebind everything in **Main menu > Controls**.

On Android, on-screen controls appear: a d-pad with A / B in menus, and a floating
stick (touch anywhere on the left) with JUMP, LIGHT, HEAVY, DODGE, GUARD and GRAB in
fights. Slide the thumb from GUARD onto HEAVY to parry. The pause button sits at the top centre,
and the system back gesture works as Esc. Bluetooth / USB controllers and keyboards work
as on desktop, and the on-screen controls hide while one is in use.

### Duelling

- Attacks come from **high, middle or low**. The marker above a fighter shows which:
  gold for a light, magenta for a vow strike, flashing white when it can be parried.
- **Block:** hold guard and match the direction (up for high, down for low).
- **Parry:** while guarding the right way, press heavy just before the hit lands.
- **Grapple:** grabs a guarding rival; then hold a direction to throw them. When
  grabbed, press grapple to counter. Attacks beat grapples.
- **Feint:** cancel a vow strike's windup with dodge, or into a grapple.

### Movement and combos

- Neutral, side and down are different attacks, on the ground and in the air.
- Heavy in the air is a rising strike; down + heavy is a plunge.
- Dodge with a direction on the ground is a dash; in the air it's a directional dodge.
- Spot dodge in the air, then attack, to use a ground move mid-air (air stance).
- Combos: when a light attack lands, go straight into a different attack, a jump or a
  dodge. Each move works once per combo.
- Jump off walls to regain air jumps. Down + jump drops through platforms.

## Layout

```
src/core    math, colors, input, audio synth
src/gfx     batched 2D GL renderer, stroke font
src/game    fighters, moves, duelling and combat rules, AI, match logic
src/net     sessions, rollback, WebSocket client
src/server  matchmaking + relay server
src/render  camera, effects, animation, fighter + stage art, HUD
src/ui      app shell and menu screens
```
