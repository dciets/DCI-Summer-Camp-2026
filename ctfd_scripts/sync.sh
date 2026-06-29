#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

if [ ! -f "$SCRIPT_DIR/.venv/bin/activate" ]; then
    echo "Missing virtual environment at $SCRIPT_DIR/.venv"
    echo "Run $SCRIPT_DIR/initial_launch.sh first, or create the venv and install ctfcli."
    exit 1
fi

if [ ! -f "$SCRIPT_DIR/.ctf/config" ]; then
    echo "Missing CTFd CLI config at $SCRIPT_DIR/.ctf/config"
    echo "Run $SCRIPT_DIR/initial_launch.sh first, or initialize ctfcli from $SCRIPT_DIR."
    exit 1
fi

cd "$SCRIPT_DIR"
source "$SCRIPT_DIR/.venv/bin/activate"

mapfile -t challenge_files < <(find "$REPO_ROOT/challenges" -name "challenge.yml" -print | sort)

if [ "${#challenge_files[@]}" -eq 0 ]; then
    echo "No challenge.yml files found under $REPO_ROOT/challenges"
    exit 0
fi

for challenge_file in "${challenge_files[@]}"; do
    echo "Syncing $challenge_file"
    ctf challenge sync "$challenge_file" "$@"
done
