#!/usr/bin/env bash
# build-apk.sh — entrypoint for the wordle client builder image.
#
# Builds the Expo/React Native client with the deployed server URL + SSL pin
# hashes baked in, and writes the APK to /workspace/output/wordle.apk. The
# challenge root is bind-mounted at /workspace (see games/README.md):
#
#   docker run --rm --user $(id -u):$(id -g) -v "$(pwd)":/workspace wordle-builder
set -euo pipefail

CHALLENGE=wordle
CLIENT=/workspace/client
ENV_FILE="$CLIENT/.env"
OUT_DIR="/workspace/output"
export CI=1

# This script runs as an arbitrary --user uid whose $HOME is often /tmp, where a
# root-owned /tmp/.android (and /tmp/.gradle) left over from the image build is
# not writable -- so the Android SDK manager and AGP fail to create/write their
# caches (AccessDeniedException / AndroidLocationsBuildService errors). Give the
# build a fresh, current-user-owned HOME so .android, .gradle, etc. all land in
# a writable place. SDK location comes from local.properties, not HOME, so this
# is safe.
export HOME="$(mktemp -d)"
export ANDROID_USER_HOME="$HOME/.android"
mkdir -p "$ANDROID_USER_HOME"

# --- Load build-time config (REQUIRED) -------------------------------------
if [ ! -f "$ENV_FILE" ]; then
    echo "ERROR: $ENV_FILE not found." >&2
    echo "       Run: cp client/.env.example client/.env  and fill it in." >&2
    exit 1
fi
# Export EXPO_PUBLIC_* so Metro inlines them into the JS bundle. Exporting them
# into the real environment also makes them win over any stale .env.production.
set -a; . "$ENV_FILE"; set +a
: "${EXPO_PUBLIC_API_URL:?set EXPO_PUBLIC_API_URL in client/.env}"
echo ">> Building $CHALLENGE client against $EXPO_PUBLIC_API_URL"

# --- SSL pin hashes --------------------------------------------------------
# The app pins the server's TLS public key (src/services/ssl.ts). The pin is
# base64(sha256(SubjectPublicKeyInfo)) of the live cert, so the builder derives
# it straight from EXPO_PUBLIC_API_URL — no need to paste it into .env. (Certs
# are issued with --reuse-key, so this key is stable across renewals.) Set the
# hashes explicitly in .env to override, e.g. to also pin a backup key.
derive_pin() {
    local url="$1" hostport host port
    hostport=${url#*://}; hostport=${hostport%%/*}
    host=${hostport%%:*}
    if [ "$hostport" = "$host" ]; then port=443; else port=${hostport##*:}; fi
    echo | openssl s_client -connect "$host:$port" -servername "$host" 2>/dev/null \
        | openssl x509 -pubkey -noout 2>/dev/null \
        | openssl pkey -pubin -outform der 2>/dev/null \
        | openssl dgst -sha256 -binary \
        | openssl enc -base64
}

if [ -z "${EXPO_PUBLIC_SSL_PIN_HASH_1:-}" ]; then
    echo ">> Deriving SSL pin hash from the deployed server..."
    PIN=$(derive_pin "$EXPO_PUBLIC_API_URL")
    if [ -z "$PIN" ]; then
        echo "ERROR: could not derive an SSL pin from $EXPO_PUBLIC_API_URL." >&2
        echo "       Is the server deployed and reachable over HTTPS? Otherwise set" >&2
        echo "       EXPO_PUBLIC_SSL_PIN_HASH_1/2 manually in client/.env." >&2
        exit 1
    fi
    export EXPO_PUBLIC_SSL_PIN_HASH_1="$PIN"
    echo ">> SSL pin: $PIN"
fi
# Pin a second key if given; otherwise reuse the first (the app expects two).
export EXPO_PUBLIC_SSL_PIN_HASH_2="${EXPO_PUBLIC_SSL_PIN_HASH_2:-$EXPO_PUBLIC_SSL_PIN_HASH_1}"

# --- Install JS deps + generate the native Android project -----------------
cd "$CLIENT"
npm ci
# android/ is generated and gitignored. Remove any stale copy from the mounted
# tree (it can carry absolute paths from another environment) and regenerate.
rm -rf android
npx expo prebuild --platform android --no-install

# --- Build a signed release APK --------------------------------------------
# Release embeds the JS bundle, so the APK is self-contained and installable
# (a debug APK would need a running Metro server). We sign with an ephemeral
# keystore so it installs directly.
#
# The challenge is a Java/OkHttp Frida hook + MITM, so it needs no NATIVE
# symbols: native libs are stripped (the default, now that app.json no longer
# sets doNotStrip). We also build only the two ABIs participants actually use --
# arm64-v8a (real phones) and x86_64 (emulators) -- dropping the 32-bit ones.
# Together these take the APK from ~760 MB to well under GitHub's 100 MB limit.
ABIS="${ANDROID_ABIS:-arm64-v8a,x86_64}"

KS=/tmp/$CHALLENGE.keystore
if [ ! -f "$KS" ]; then
    keytool -genkeypair -keystore "$KS" -storepass android -keypass android \
        -alias ctf -keyalg RSA -keysize 2048 -validity 10000 \
        -dname "CN=CTF, O=CTF, C=US" >/dev/null 2>&1
fi

cd android
./gradlew --no-daemon assembleRelease \
    -PreactNativeArchitectures="$ABIS" \
    -Pandroid.injected.signing.store.file="$KS" \
    -Pandroid.injected.signing.store.password=android \
    -Pandroid.injected.signing.key.alias=ctf \
    -Pandroid.injected.signing.key.password=android

APK_BUILT="app/build/outputs/apk/release/app-release.apk"
if [ ! -f "$APK_BUILT" ]; then
    echo "ERROR: expected $APK_BUILT not found after build." >&2
    exit 1
fi

mkdir -p "$OUT_DIR"
APK="$OUT_DIR/$CHALLENGE.apk"
cp "$APK_BUILT" "$APK"
echo ">> Built $APK"
