#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

cd "$SCRIPT_DIR"

if [ -f "$SCRIPT_DIR/.venv/bin/activate" ]; then
    source "$SCRIPT_DIR/.venv/bin/activate"
fi

find pages/assets -type f -print | sort | while IFS= read -r media_file; do
    media_key="media/$(basename "$media_file")"
    if grep -Fq "${media_key} = " "$SCRIPT_DIR/.ctf/config"; then
        echo "Refreshing media: $media_key"
        ctf media rm "$media_key"
    else
        echo "Adding media: $media_key"
    fi

    ctf media add "$media_file"
done

find pages -type f \( -name "*.md" -o -name "*.html" \) -print | sort | while IFS= read -r page_file; do
    page_file="${page_file#pages/}"
    ctf pages sync --page "$page_file" || ctf pages push --page "$page_file"
done
