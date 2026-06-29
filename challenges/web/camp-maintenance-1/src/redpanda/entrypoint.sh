#!/bin/sh
# 1. Generate redpanda.yaml from template.
# 2. Start Redpanda in the background.
# 3. Bootstrap the 'internal' superuser (schema_registry_client needs SASL creds
#    even when connecting to a no-auth listener — Redpanda v24 behaviour).
# 4. Forward signals and wait.
set -e

EXTERNAL_HOST="${EXTERNAL_HOST:-localhost}"
KAFKA_PORT="${KAFKA_PORT:-19092}"
INTERNAL_PASSWORD="${INTERNAL_PASSWORD:-rp-schema-2026}"

sed \
  -e "s|\${EXTERNAL_HOST}|${EXTERNAL_HOST}|g" \
  -e "s|\${KAFKA_PORT}|${KAFKA_PORT}|g" \
  -e "s|\${INTERNAL_PASSWORD}|${INTERNAL_PASSWORD}|g" \
  /etc/redpanda/redpanda.yaml.tmpl > /etc/redpanda/redpanda.yaml

# Start in background so we can run Admin API commands to bootstrap the user.
rpk redpanda start --smp=1 --reserve-memory=0M --overprovisioned --check=false &
RP_PID=$!

trap 'kill "$RP_PID" 2>/dev/null; wait "$RP_PID" 2>/dev/null' TERM INT

# Wait for the Admin API (no auth required by default).
echo "[entrypoint] Waiting for Admin API ..."
until rpk security user list -X admin.hosts=localhost:9644 >/dev/null 2>&1; do
    sleep 1
done

# Set superusers via the cluster config API.
# The YAML value is a bootstrap hint only; Redpanda v24 enforces the live
# cluster property, so we must set it explicitly here.
echo "[entrypoint] Setting superusers ..."
rpk cluster config set superusers '["ANONYMOUS","","internal"]' \
    -X admin.hosts=localhost:9644

# Create the internal SCRAM user.
# '|| true' is safe: re-running on restart just reports the user already exists.
echo "[entrypoint] Creating 'internal' superuser ..."
rpk security user create internal \
    --password "${INTERNAL_PASSWORD}" \
    --mechanism scram-sha-256 \
    -X admin.hosts=localhost:9644 2>/dev/null || true

echo "[entrypoint] Bootstrap complete."
wait "${RP_PID}"
