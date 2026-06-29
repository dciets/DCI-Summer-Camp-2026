#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ -z "${1:-}" ]; then
    echo "Usage: $0 <url> <path to .ctfd.yaml> <admin email> <admin password>"
    exit 1
fi

if [ -z "${2:-}" ]; then
    echo "Usage: $0 <url> <path to .ctfd.yaml> <admin email> <admin password>"
    exit 1
fi

if [ -z "${3:-}" ]; then
    echo "Usage: $0 <url> <path to .ctfd.yaml> <admin email> <admin password>"
    exit 1
fi

if [ -z "${4:-}" ]; then
    echo "Usage: $0 <url> <path to .ctfd.yaml> <admin email> <admin password>"
    exit 1
fi

"$SCRIPT_DIR/ctfd-setup" \
    --url "$1" \
    --file "$2" \
    --admin.name="admin" \
    --admin.email="$3" \
    --admin.password="$4"\
    --theme.settings "$SCRIPT_DIR/theme_settings.json"
