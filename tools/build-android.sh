#!/usr/bin/env bash
# Build dist/android/ironvow.apk without Gradle: NDK clang for the game (a
# NativeActivity library), OpenSSL built from source for wss://, javac + d8 for the
# small activity class, aapt2 for the manifest and resources, then zipalign + apksigner.
# The SDK pieces are installed by tools/android-sdk.sh on first use.
#
# Environment: ABIS (default "arm64-v8a armeabi-v7a x86_64"), and for a release key
# ANDROID_KEYSTORE, ANDROID_KEY_ALIAS, ANDROID_KEYSTORE_PASS (default: the standard
# debug key in ~/.android/debug.keystore, created if missing).
set -euo pipefail

cd "$(dirname "$0")/.."
ROOT=$(pwd)
source tools/android-sdk.sh
export PATH="$JAVA_HOME/bin:$PATH"

API=26
TARGET_API=35
ABIS="${ABIS:-arm64-v8a armeabi-v7a x86_64}"
GLFW_VER=3.4
OPENSSL_VER=3.5.10
WORK="$ROOT/build/android"
OUT="$ROOT/dist/android"
TC="$NDK/toolchains/llvm/prebuilt/linux-x86_64"
GLUE="$NDK/sources/android/native_app_glue"
JOBS=$(nproc 2>/dev/null || echo 4)
mkdir -p "$WORK/dl" "$OUT"

# 1. GLFW's header only: the game keeps its key / gamepad codes on every platform.
GLFW_INC="$WORK/glfw-$GLFW_VER/include"
if [ ! -f "$GLFW_INC/GLFW/glfw3.h" ]; then
  curl -fsSL -o "$WORK/dl/glfw.zip" "https://github.com/glfw/glfw/releases/download/$GLFW_VER/glfw-$GLFW_VER.zip"
  (cd "$WORK" && python3 -I -m zipfile -e dl/glfw.zip .)
fi

# 2. OpenSSL (static) for each ABI, built once.
OSSL_SRC="$WORK/openssl-$OPENSSL_VER"
if [ ! -d "$OSSL_SRC" ]; then
  curl -fsSL -o "$WORK/dl/openssl.tar.gz" \
    "https://github.com/openssl/openssl/releases/download/openssl-$OPENSSL_VER/openssl-$OPENSSL_VER.tar.gz"
  tar -xzf "$WORK/dl/openssl.tar.gz" -C "$WORK"
fi

triple() {
  case $1 in
    arm64-v8a) echo aarch64-linux-android ;;
    armeabi-v7a) echo armv7a-linux-androideabi ;;
    x86_64) echo x86_64-linux-android ;;
    x86) echo i686-linux-android ;;
    *) echo "unknown ABI $1" >&2; exit 1 ;;
  esac
}
ossl_target() {
  case $1 in
    arm64-v8a) echo android-arm64 ;; armeabi-v7a) echo android-arm ;;
    x86_64) echo android-x86_64 ;; x86) echo android-x86 ;;
  esac
}

build_openssl() {
  local abi=$1 prefix="$WORK/openssl/$1"
  [ -f "$prefix/lib/libssl.a" ] && [ -f "$prefix/lib/libcrypto.a" ] && return
  echo "Building OpenSSL $OPENSSL_VER for $abi"
  local bdir="$WORK/openssl-build/$abi"
  rm -rf "$bdir" && mkdir -p "$bdir"
  (cd "$bdir" && ANDROID_NDK_ROOT="$NDK" PATH="$TC/bin:$PATH" \
    perl "$OSSL_SRC/Configure" "$(ossl_target "$abi")" \
      no-shared no-tests no-docs no-apps no-ui-console --prefix="$prefix" --libdir=lib >/dev/null &&
    ANDROID_NDK_ROOT="$NDK" PATH="$TC/bin:$PATH" make -j"$JOBS" build_libs >/dev/null &&
    ANDROID_NDK_ROOT="$NDK" PATH="$TC/bin:$PATH" make install_dev >/dev/null)
}

# 3. The game library for each ABI (incremental).
SRCS=$(find src -name '*.cpp' -not -path 'src/server/*' | sort)
build_game() {
  local abi=$1 t; t=$(triple "$abi")
  local cxx="$TC/bin/$t$API-clang++" cc="$TC/bin/$t$API-clang"
  local ssl="$WORK/openssl/$abi" obj="$WORK/obj/$abi" lib="$WORK/apk/lib/$abi"
  local flags="-std=c++17 -O2 -fPIC -Wall -Wextra -ffunction-sections -fdata-sections -I$GLFW_INC -I$ssl/include -I$GLUE"
  mkdir -p "$obj" "$lib"
  local pids=() newest
  newest=$(find src -name '*.h' -printf '%T@\n' | sort -n | tail -1)
  for src in $SRCS; do
    local o="$obj/$(echo "${src#src/}" | tr '/' '_' | sed 's/\.cpp$/.o/')"
    if [ ! -f "$o" ] || [ "$src" -nt "$o" ] || [ "$(stat -c %Y "$o")" -lt "${newest%.*}" ]; then
      "$cxx" $flags -c "$src" -o "$o" &
      pids+=($!)
      if [ ${#pids[@]} -ge "$JOBS" ]; then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
    fi
  done
  for p in "${pids[@]}"; do wait "$p"; done
  # Drop objects of sources that no longer exist.
  for o in "$obj"/*.o; do
    [ -e "$o" ] || continue
    local base; base=$(basename "$o" .o)
    [ "$base" = native_app_glue ] && continue
    echo "$SRCS" | tr '/' '_' | grep -Fqx "src_$base.cpp" || rm -f "$o"
  done
  "$cc" -O2 -fPIC -I"$GLUE" -c "$GLUE/android_native_app_glue.c" -o "$obj/native_app_glue.o"
  "$cxx" -shared -o "$lib/libironvow.so" "$obj"/*.o "$ssl/lib/libssl.a" "$ssl/lib/libcrypto.a" \
    -landroid -llog -lEGL -lGLESv2 -laaudio -static-libstdc++ \
    -u ANativeActivity_onCreate -Wl,--gc-sections -Wl,--no-undefined -Wl,-z,max-page-size=16384
  "$TC/bin/llvm-strip" --strip-unneeded "$lib/libironvow.so"
}

rm -rf "$WORK/apk/lib"
for abi in $ABIS; do
  build_openssl "$abi"
  build_game "$abi"
done

# 4. Java activity -> classes.dex.
rm -rf "$WORK/classes" "$WORK/dex" && mkdir -p "$WORK/classes" "$WORK/dex"
javac -source 8 -target 8 -Xlint:-options -bootclasspath "$ANDROID_JAR" -classpath "$ANDROID_JAR" \
  -d "$WORK/classes" $(find android/java -name '*.java')
"$BT/d8" --release --min-api $API --lib "$ANDROID_JAR" --output "$WORK/dex" $(find "$WORK/classes" -name '*.class')

# 5. Manifest + resources, then add the code and sign.
VERSION_CODE=$(git rev-list --count HEAD 2>/dev/null || echo 1)
rm -f "$WORK/res.zip" "$WORK"/*.apk
"$BT/aapt2" compile --dir android/res -o "$WORK/res.zip"
"$BT/aapt2" link -o "$WORK/unsigned.apk" -I "$ANDROID_JAR" --manifest android/AndroidManifest.xml "$WORK/res.zip" \
  --min-sdk-version $API --target-sdk-version $TARGET_API --version-code "$VERSION_CODE" --version-name "1.0.$VERSION_CODE"
(cd "$WORK/dex" && zip -q "$WORK/unsigned.apk" classes.dex)
(cd "$WORK/apk" && zip -qr "$WORK/unsigned.apk" lib)
"$BT/zipalign" -f 4 "$WORK/unsigned.apk" "$WORK/aligned.apk"

KS="${ANDROID_KEYSTORE:-$HOME/.android/debug.keystore}"
ALIAS="${ANDROID_KEY_ALIAS:-androiddebugkey}"
PASS="${ANDROID_KEYSTORE_PASS:-android}"
if [ ! -f "$KS" ] && [ -z "${ANDROID_KEYSTORE:-}" ]; then
  mkdir -p "$(dirname "$KS")"
  keytool -genkeypair -keystore "$KS" -storepass android -keypass android -alias androiddebugkey \
    -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US" >/dev/null
fi
"$BT/apksigner" sign --ks "$KS" --ks-key-alias "$ALIAS" --ks-pass "pass:$PASS" --key-pass "pass:$PASS" \
  --out "$OUT/ironvow.apk" "$WORK/aligned.apk"
"$BT/apksigner" verify "$OUT/ironvow.apk"
rm -f "$OUT/ironvow.apk.idsig"
echo "Built $OUT/ironvow.apk ($ABIS)"
