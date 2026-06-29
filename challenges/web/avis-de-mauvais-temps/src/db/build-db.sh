#!/bin/sh

set -eu
cd "$(dirname "$0")"
rm -f schedule.sqlite
sqlite3 schedule.sqlite < seed.sql
echo "built $(pwd)/schedule.sqlite"
