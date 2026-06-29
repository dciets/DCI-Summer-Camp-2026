#!/usr/bin/env bash

set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
worlds_dir="${1:-$script_dir/resources/worlds}"
output_dir="${2:-$script_dir/build/dfs/worlds}"

python3 "$script_dir/generate_world_files.py" "$worlds_dir" "$output_dir"