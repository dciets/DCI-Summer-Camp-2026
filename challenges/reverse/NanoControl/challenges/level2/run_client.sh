#!/bin/sh
set -eu

old_tty=$(stty -g)
restore_tty() {
    stty "$old_tty"
}
trap restore_tty EXIT INT TERM

host="${1:-localhost}"
port="${2:-8082}"
if [ "$#" -gt 0 ]; then
    shift
fi
if [ "$#" -gt 0 ]; then
    shift
fi

stty raw -echo
nc "$@" "$host" "$port"
