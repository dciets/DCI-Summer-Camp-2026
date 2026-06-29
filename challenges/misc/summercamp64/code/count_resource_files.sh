#!/usr/bin/env bash

set -euo pipefail

# Defaults to counting world definition files.
dir="${1:-resources/gfx}"
pattern="${2:-*.png}"

if [[ ! -d "$dir" ]]; then
    echo 0
    exit 0
fi

find "$dir" -maxdepth 1 -type f -name "$pattern" | wc -l | tr -d '[:space:]'
