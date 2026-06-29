#!/usr/bin/env bash
# build-apk.sh — entrypoint for the trex-runner client builder image.
#
# Builds the Android client with the deployed server URL baked in and writes the
# signed APK to /workspace/output/trex-runner.apk. The challenge root is
# bind-mounted at /workspace (see games/README.md):
#
#   docker run --rm --user $(id -u):$(id -g) -v "$(pwd)":/workspace trex-runner-builder
set -euo pipefail

CHALLENGE=trex-runner
CLIENT=/workspace/client
ENV_FILE="$CLIENT/.env"
OUT_DIR="/workspace/output"

# --- Load build-time config (REQUIRED) -------------------------------------
if [ ! -f "$ENV_FILE" ]; then
    echo "ERROR: $ENV_FILE not found." >&2
    echo "       Run: cp client/.env.example client/.env  and fill it in." >&2
    exit 1
fi
set -a; . "$ENV_FILE"; set +a

if [ -z "${SERVER_URL:-}" ]; then
    echo "ERROR: SERVER_URL is empty in $ENV_FILE (required)." >&2
    exit 1
fi
export SERVER_URL
echo ">> Building $CHALLENGE client against SERVER_URL=$SERVER_URL"

# --- Compile the APK (SERVER_URL injected via BuildConfig) ------------------
# Debug variant on purpose: the intended solve is to hook the live native state
# with Frida, NOT to reverse a stripped binary. The debug APK keeps Java/Kotlin
# unminified, packages unstripped native libs (see app/build.gradle.kts
# `keepDebugSymbols`), is debuggable, and is already signed with the Android
# debug key — so it installs directly.
cd "$CLIENT/android"
# The source tree is bind-mounted, so it may carry generated build dirs from a
# previous environment. app/.cxx in particular bakes in absolute paths, which
# breaks Gradle's native *clean* task (`ninja: chdir ... No such file`). Remove
# the generated dirs ourselves and do a fresh build instead of `gradlew clean`.
rm -rf app/.cxx app/build build
./gradlew --no-daemon assembleDebug

APK_BUILT="app/build/outputs/apk/debug/app-debug.apk"
if [ ! -f "$APK_BUILT" ]; then
    echo "ERROR: expected $APK_BUILT not found after build." >&2
    exit 1
fi

mkdir -p "$OUT_DIR"
APK="$OUT_DIR/$CHALLENGE.apk"
cp "$APK_BUILT" "$APK"
echo ">> Built $APK"
