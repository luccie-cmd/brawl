#!/usr/bin/env bash
# Installs the Android command-line SDK pieces the Android build needs (once):
# platform-tools, build-tools, one platform and the NDK. Location: $ANDROID_HOME,
# default ~/Android/Sdk. Source this file to get the exported variables.
set -euo pipefail

ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}"
BUILD_TOOLS=35.0.0
PLATFORM=android-35
NDK_VER=27.2.12479018
CMDLINE_ZIP=commandlinetools-linux-13114758_latest.zip

# sdkmanager and apksigner need Java 17+.
if [ -z "${JAVA_HOME:-}" ] || ! "$JAVA_HOME/bin/java" -version 2>&1 | grep -qE 'version "(1[7-9]|2[0-9])'; then
  for j in /usr/lib/jvm/java-2[0-9]-openjdk /usr/lib/jvm/java-1[7-9]-openjdk /usr/lib/jvm/*; do
    if [ -x "$j/bin/java" ] && "$j/bin/java" -version 2>&1 | grep -qE 'version "(1[7-9]|2[0-9])'; then JAVA_HOME=$j; break; fi
  done
fi
[ -n "${JAVA_HOME:-}" ] || { echo "Java 17 or newer is required for the Android tools"; exit 1; }
export JAVA_HOME ANDROID_HOME

SDKMANAGER="$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager"
if [ ! -x "$SDKMANAGER" ]; then
  echo "Installing Android command-line tools into $ANDROID_HOME"
  tmp=$(mktemp -d)
  curl -fsSL -o "$tmp/tools.zip" "https://dl.google.com/android/repository/$CMDLINE_ZIP"
  (cd "$tmp" && python3 -I -m zipfile -e tools.zip .)
  mkdir -p "$ANDROID_HOME/cmdline-tools"
  rm -rf "$ANDROID_HOME/cmdline-tools/latest"
  mv "$tmp/cmdline-tools" "$ANDROID_HOME/cmdline-tools/latest"
  chmod +x "$ANDROID_HOME"/cmdline-tools/latest/bin/*
  rm -rf "$tmp"
fi

NDK="$ANDROID_HOME/ndk/$NDK_VER"
BT="$ANDROID_HOME/build-tools/$BUILD_TOOLS"
if [ ! -d "$NDK" ] || [ ! -x "$BT/aapt2" ] || [ ! -f "$ANDROID_HOME/platforms/$PLATFORM/android.jar" ]; then
  yes | "$SDKMANAGER" --licenses >/dev/null || true
  "$SDKMANAGER" "platform-tools" "build-tools;$BUILD_TOOLS" "platforms;$PLATFORM" "ndk;$NDK_VER"
fi
export NDK BT ANDROID_JAR="$ANDROID_HOME/platforms/$PLATFORM/android.jar"
