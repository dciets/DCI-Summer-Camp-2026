#!/bin/sh
set -eu

mount -o remount,hidepid=2 /proc

exec "$@"
