#!/usr/bin/env sh

case "${1:-}" in
  -i)
    mise run input-o
    ;;
  --debug)
    mise run clean
    mise exec -- env DEBUG_BUILD=1 make all
    mise exec -- sh -c '"$ARES" --setting Boot/Debugger=true SUMMERCAMP.z64'
    ;;
  --publicrom)
    mise run clean
    mise exec -- env PUBLIC_ROM=1 make all
    mise exec -- sh -c '"$ARES" SUMMERCAMP.z64'
    ;;
  "")
    mise run clean
    mise run build
    mise run ares
    ;;
  *)
    echo "Usage: $0 [-i|--debug|--publicrom]" >&2
    exit 1
    ;;
esac
