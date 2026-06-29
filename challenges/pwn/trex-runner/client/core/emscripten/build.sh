#!/usr/bin/env bash
# Build the shared C++ core to WASM for the Node server. Outputs game_core.{js,wasm}
# into server/src/wasm/. Requires the emsdk (see repo root: ./emsdk/emsdk_env.sh).
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CORE_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
REPO_DIR="$(cd "$CORE_DIR/.." && pwd)"
OUT_DIR="$REPO_DIR/server/src/wasm"

# Activate emscripten (override EMSDK_DIR to point elsewhere).
EMSDK_DIR="${EMSDK_DIR:-$REPO_DIR/emsdk}"
# shellcheck disable=SC1091
source "$EMSDK_DIR/emsdk_env.sh" >/dev/null 2>&1

mkdir -p "$OUT_DIR"

emcc "$CORE_DIR/src/game_core.cpp" \
  -O3 -I"$CORE_DIR/include" \
  -sWASM_BIGINT \
  -sMODULARIZE -sEXPORT_NAME=createCore \
  -sENVIRONMENT=node \
  -sEXPORTED_FUNCTIONS=_core_verify,_core_protocol_version,_malloc,_free \
  -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,setValue,getValue \
  -sALLOW_MEMORY_GROWTH=1 \
  -o "$OUT_DIR/game_core.js"

echo "Built -> $OUT_DIR/game_core.js (+ .wasm)"
