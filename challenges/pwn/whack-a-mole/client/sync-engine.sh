#!/usr/bin/env bash
# Copy the shared engine sources into the Unity project.
#
# The engine in ../server/engine is the single source of truth, compiled by BOTH
# the server (.csproj reference) and the Unity client. Unity can't reference a
# .csproj directly, so we mirror the .cs files into Assets/Engine/ (which has an
# .asmdef so they compile as the WhackEngine assembly inside Unity).
#
# Run this before opening/building the Unity project, and again whenever the
# engine changes. The copied files are git-ignored to avoid a second source of
# truth — see .gitignore.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
src="$here/../server/engine"
dst="$here/WhackAMole/Assets/Engine"

mkdir -p "$dst"
# Remove previously synced sources (keep the .asmdef and Unity .meta files).
find "$dst" -maxdepth 1 -name '*.cs' -delete

count=0
for f in "$src"/*.cs; do
  cp "$f" "$dst/"
  count=$((count + 1))
done

echo "Synced $count engine source file(s) -> $dst"
