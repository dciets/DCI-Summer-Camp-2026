#!/bin/sh
# docker-entrypoint.sh — load the build-time config baked into this image, then
# exec the app.
#
# Values come from /app/.env, which is created by copying .env.example and
# filling in the real flag/secrets BEFORE `docker build` (the Dockerfile requires
# it and COPYs it into the image, so a correctly built image always has it).
#
# Each non-comment KEY=value line is exported verbatim (no shell expansion, so
# values may safely contain $, backticks, etc.). For .NET, Security__HmacKey
# maps to the config path Security:HmacKey and overrides appsettings.json. A
# variable already present in the environment (e.g. PORT injected by the deploy
# systemd unit) is left as-is — runtime wins, .env only fills in what is unset.
set -e

ENV_FILE=/app/.env
if [ ! -f "$ENV_FILE" ]; then
    echo "ERROR: $ENV_FILE not found in image — build it with a real .env baked in" >&2
    exit 1
fi

while IFS= read -r line || [ -n "$line" ]; do
    case "$line" in ''|\#*) continue ;; esac
    key=${line%%=*}
    if printenv "$key" >/dev/null 2>&1; then continue; fi  # already set: runtime wins
    export "$line"
done < "$ENV_FILE"

exec "$@"
