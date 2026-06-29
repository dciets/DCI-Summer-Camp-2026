#!/usr/bin/env sh

case "${1:-}" in
  -i)
    mise run input-o
    ;;
  --debug)
    mise run clean
    mise exec -- env DEBUG_BUILD=1 make all
    ;;
  --publicrom)
    mise run clean
    mise exec -- env PUBLIC_ROM=1 make all
    ;;
  "")
    mise run clean
    mise run build
    ;;
  *)
    echo "Usage: $0 [-i|--debug|--publicrom]" >&2
    exit 1
    ;;
esac
