#!/usr/bin/env bash
# Cross-compile Ironvow for 64-bit Windows (10/11) from Linux using zig's bundled
# MinGW toolchain. GLFW is built from its official source release and linked
# statically, producing a single self-contained dist/windows/ironvow.exe.
set -euo pipefail

cd "$(dirname "$0")/.."
GLFW_VER=3.4
WORK=build/win
GLFW_DIR="$WORK/glfw-$GLFW_VER"
OUT=dist/windows
TARGET=x86_64-windows-gnu
JOBS=$(nproc 2>/dev/null || echo 4)

command -v zig >/dev/null || { echo "zig is required (https://ziglang.org)"; exit 1; }
mkdir -p "$WORK/obj/glfw" "$WORK/obj/game" "$OUT"

# 1. Fetch GLFW source (only once).
if [ ! -d "$GLFW_DIR" ]; then
  mkdir -p "$WORK/dl"
  curl -fsSL -o "$WORK/dl/glfw.zip" "https://github.com/glfw/glfw/releases/download/$GLFW_VER/glfw-$GLFW_VER.zip"
  (cd "$WORK" && python3 -I -m zipfile -e dl/glfw.zip .)
fi

# 2. Build GLFW's Win32 backend as a static library.
GLFW_LIB="$WORK/libglfw3.a"
if [ ! -f "$GLFW_LIB" ]; then
  GSRC="$GLFW_DIR/src"
  FILES="context init input monitor platform vulkan window egl_context osmesa_context
         null_init null_monitor null_window null_joystick
         win32_init win32_joystick win32_module win32_monitor win32_thread win32_time win32_window wgl_context"
  for f in $FILES; do
    zig cc -target $TARGET -O2 -D_GLFW_WIN32 -c "$GSRC/$f.c" -o "$WORK/obj/glfw/$f.o" &
  done
  wait
  zig ar rcs "$GLFW_LIB" "$WORK"/obj/glfw/*.o
fi

# 3. Compile the game.
CXXFLAGS="-target $TARGET -std=c++17 -O2 -I$GLFW_DIR/include"
pids=()
for src in $(find src -name '*.cpp' -not -path 'src/relay/*'); do
  obj="$WORK/obj/game/$(echo "${src#src/}" | tr '/' '_' | sed 's/\.cpp$/.o/')"
  if [ ! -f "$obj" ] || [ "$src" -nt "$obj" ] || [ -n "$(find src -name '*.h' -newer "$obj" -print -quit)" ]; then
    zig c++ $CXXFLAGS -c "$src" -o "$obj" &
    pids+=($!)
    if [ ${#pids[@]} -ge "$JOBS" ]; then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
  fi
done
for p in "${pids[@]}"; do wait "$p"; done

# 4. Link: GUI subsystem (no console window), everything static.
zig c++ -target $TARGET -o "$OUT/ironvow.exe" "$WORK"/obj/game/*.o "$GLFW_LIB" \
  -lopengl32 -lgdi32 -luser32 -lshell32 -lwinmm -lws2_32 -Wl,--subsystem,windows -static

# 5. Standalone console relay server.
zig c++ -target $TARGET -std=c++17 -O2 -o "$OUT/ironvow-relay.exe" \
  src/relay/main.cpp src/net/relay.cpp src/net/socket.cpp src/net/stun.cpp -lws2_32 -static

rm -f "$OUT"/*.pdb
echo "Built $OUT/ironvow.exe and $OUT/ironvow-relay.exe"
