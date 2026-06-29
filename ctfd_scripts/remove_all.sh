#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
YES=false

for arg in "$@"; do
    case "$arg" in
        -y|--yes)
            YES=true
            ;;
        -h|--help)
            echo "Usage: $0 [--yes]"
            echo
            echo "Options:"
            echo "  -y, --yes    Delete all remote challenges without prompting."
            exit 0
            ;;
        *)
            echo "Unknown argument: $arg"
            echo "Usage: $0 [--yes]"
            exit 1
            ;;
    esac
done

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

if [ "$YES" != true ]; then
    printf "This will delete every challenge from the configured CTFd instance. Type 'delete all' to continue: "
    read -r confirmation

    if [ "$confirmation" != "delete all" ]; then
        echo "Aborted."
        exit 1
    fi
fi

cd "$SCRIPT_DIR"
source "$SCRIPT_DIR/.venv/bin/activate"

python "$SCRIPT_DIR/remove.py"
