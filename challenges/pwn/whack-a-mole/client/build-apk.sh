#!/usr/bin/env bash
# build-apk.sh — entrypoint for the whack-a-mole Unity client builder image.
#
# Builds the Unity client headless with the deployed server URL baked in and
# writes /workspace/output/whack-a-mole.apk. The challenge root is bind-mounted
# at /workspace:
#   docker run --rm --user $(id -u):$(id -g) -v "$(pwd)":/workspace whack-a-mole-builder
#
# Layout under /workspace:
#   /workspace/client/            build config (.env) + this script
#   /workspace/client/WhackAMole/ the Unity project (Assets, ProjectSettings, ...)
#   /workspace/output/            the built APK
#
# ANDROID_ARCHS selects the ABIs (default arm64,x86_64). On Unity 2022.3 x86_64
# produces a real native slice (runs on the standard x86_64 emulator).
#
# Needs a Unity license. Unity removed manual .alf/.ulf web activation for
# Personal, and a machine-bound .ulf doesn't work inside a container, so this
# uses ONLINE activation: UNITY_SERIAL + UNITY_EMAIL + UNITY_PASSWORD (from a
# free Personal license activated once in Unity Hub — see client/.env.example).
# The seat is returned at the end.
set -euo pipefail

CLIENT=/workspace/client                 # build config (.env) lives here
PROJECT="$CLIENT/WhackAMole"             # the Unity project
ENV_FILE="$CLIENT/.env"
OUT_DIR=/workspace/output
LIC_DIR="$HOME/.local/share/unity3d/Unity"

export ANDROID_ARCHS="${ANDROID_ARCHS:-arm64,x86_64}"   # read by BuildScript.ResolveArchitectures

run_unity() { unity-editor -batchmode -nographics -quit -logFile - "$@"; }

# --- config (REQUIRED) -----------------------------------------------------
if [ ! -f "$ENV_FILE" ]; then
    echo "ERROR: $ENV_FILE not found. Run: cp client/.env.example client/.env and fill it in." >&2
    exit 1
fi
set -a; . "$ENV_FILE"; set +a
: "${SERVER_URL:?set SERVER_URL in client/.env}"

# --- license: online activation (serial + account) -------------------------
: "${UNITY_SERIAL:?set UNITY_SERIAL in client/.env (see client/.env.example)}"
: "${UNITY_EMAIL:?set UNITY_EMAIL in client/.env}"
: "${UNITY_PASSWORD:?set UNITY_PASSWORD in client/.env}"

mkdir -p "$LIC_DIR"
echo ">> Activating Unity online (serial)..."
run_unity -serial "$UNITY_SERIAL" -username "$UNITY_EMAIL" -password "$UNITY_PASSWORD"
# Personal allows only a few activations — always return the seat, even on build
# failure, so repeated builds don't exhaust them.
return_license() {
    echo ">> Returning Unity license seat..."
    run_unity -returnlicense -username "$UNITY_EMAIL" -password "$UNITY_PASSWORD" || true
}
trap return_license EXIT

# The project tree is bind-mounted, so it may carry state from a host editor or
# an earlier aborted run:
#   - .utmp/ bakes in absolute CMake paths that break the in-container IL2CPP
#     build (same failure mode as a stale Gradle .cxx).
#   - Temp/UnityLockfile makes Unity abort with "another Unity instance is
#     running with this project open". Safe to delete here: no editor runs inside
#     the container. (Make sure your HOST editor is closed, or you'd have two
#     instances on the same bind-mounted project.)
# Remove both so Unity starts clean.
rm -rf "$PROJECT/.utmp"
rm -f "$PROJECT/Temp/UnityLockfile"

mkdir -p "$OUT_DIR"
echo ">> Building whack-a-mole APK (ANDROID_ARCHS=$ANDROID_ARCHS) against SERVER_URL=$SERVER_URL"
# BuildScript.BuildAndroid bakes -serverUrl into a throwaway scene copy and
# writes the APK to -buildOutput.
run_unity \
    -projectPath "$PROJECT" \
    -buildTarget Android \
    -executeMethod BuildScript.BuildAndroid \
    -serverUrl "$SERVER_URL" \
    -buildOutput "$OUT_DIR/whack-a-mole.apk"

if [ ! -f "$OUT_DIR/whack-a-mole.apk" ]; then
    echo "ERROR: build finished but $OUT_DIR/whack-a-mole.apk is missing (see Unity log above)." >&2
    exit 1
fi
echo ">> Built $OUT_DIR/whack-a-mole.apk"
