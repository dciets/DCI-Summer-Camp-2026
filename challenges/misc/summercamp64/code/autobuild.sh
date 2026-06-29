#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="/home/massi/DCISummerCamp2026/challenges/Misc/N64/code"
ROM_REPO_DIR="$PROJECT_DIR/summercamp-n64-rom"
SOURCE_BRANCH="real-hardware-n64"
TARGET_BRANCH="main"
ROM_NAME="SUMMERCAMP.z64"

cd "$PROJECT_DIR"

git fetch origin "$SOURCE_BRANCH"
current_head="$(git rev-parse HEAD)"
remote_head="$(git rev-parse "origin/$SOURCE_BRANCH")"

if [ "$current_head" = "$remote_head" ]; then
    echo "No new commits on origin/$SOURCE_BRANCH"
    exit 0
fi

# This script rebuilds from the source branch tip, so it should run in a
# dedicated checkout and not in a working tree with uncommitted changes.
if [ -n "$(git status --porcelain)" ]; then
    echo "Refusing to build from a dirty working tree: $PROJECT_DIR" >&2
    exit 1
fi

git reset --hard "origin/$SOURCE_BRANCH"

export N64_INST="$PROJECT_DIR/toolchain"
"$PROJECT_DIR/build.sh"

mv "$PROJECT_DIR/$ROM_NAME" "$ROM_REPO_DIR/$ROM_NAME"

git -C "$ROM_REPO_DIR" add "$ROM_NAME"

if git -C "$ROM_REPO_DIR" diff --cached --quiet; then
    echo "ROM repo has no changes to commit"
    exit 0
fi

git -C "$ROM_REPO_DIR" commit -m "Auto-build: update ROM from $SOURCE_BRANCH at $remote_head"
git -C "$ROM_REPO_DIR" push origin "$TARGET_BRANCH"

cd $PROJECT_DIR
rm "libdragon"