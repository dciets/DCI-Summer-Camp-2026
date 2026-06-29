#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

URL="${URL:-http://localhost}"
ADMIN_EMAIL="${ADMIN_EMAIL:-admin@admin.com}"
ADMIN_PASSWORD="${ADMIN_PASSWORD:-admin}"
FULL=false

for arg in "$@"; do
    case "$arg" in
        --full)
            FULL=true
            ;;
        -h|--help)
            echo "Usage: $0 [--full]"
            echo
            echo "Options:"
            echo "  --full    Install or update all challenges after initializing ctfcli."
            exit 0
            ;;
        *)
            echo "Unknown argument: $arg"
            echo "Usage: $0 [--full]"
            exit 1
            ;;
    esac
done

cd "$SCRIPT_DIR"

./setup.sh "$URL" "$SCRIPT_DIR/.ctfd.yaml" "$ADMIN_EMAIL" "$ADMIN_PASSWORD"

if [ -d "$SCRIPT_DIR/.venv" ]; then
    echo "Virtual environment already exists. Activating..."
else
    python3 -m venv "$SCRIPT_DIR/.venv"
fi

source "$SCRIPT_DIR/.venv/bin/activate"

python -m pip install --upgrade pip
python -m pip install ctfcli requests


if [ -d "$SCRIPT_DIR/.ctf" ]; then
    rm -rf "$SCRIPT_DIR/.ctf"
fi
TOKEN="$(python "$SCRIPT_DIR/generate_token.py" "$URL" "$ADMIN_PASSWORD")"
printf '%s\n%s\ny\n' "$URL" "$TOKEN" | ctf init --no_commit

if [ "$FULL" = true ]; then
    ./add_all.sh
else
    echo "Skipping challenge install. Re-run with --full to install all challenges."
fi

./load_pages.sh
