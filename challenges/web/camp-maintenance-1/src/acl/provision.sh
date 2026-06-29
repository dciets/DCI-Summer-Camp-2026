#!/bin/sh
# Provision the 'player' SASL user and read-only ACLs on the EXTERNAL listener.
#
# This script runs on the INTERNAL listener (redpanda:9092, no auth required),
# so no credentials are needed here. The ANONYMOUS superuser has full admin
# access on the internal network.
#
# What 'player' can do:
#   - Consume (READ + DESCRIBE) all camp.* topics from any offset
#   - Use the consumer groups listed below (not arbitrary group names)
#   - Fetch cluster metadata (DESCRIBE on cluster)
#
# What 'player' cannot do:
#   - Produce to any topic (WRITE not granted)
#   - Create topics (CREATE not granted)
#   - Delete topics or records (DELETE not granted)
#   - Alter topic configs (ALTER / ALTER_CONFIGS not granted)
#   - Delete consumer groups (DELETE on group not granted)
#   - Use group names outside the allowed set (see below)
#
# Consumer groups players may use:
#   maintenance-bot   — planted group for "Couche d'oubli" (committed to end)
#   camp-dashboard    — dashboard SSE consumer
#   nanobot-relay     — planted group for "L'offset se souvient"
#   solver-*          — any group whose name starts with "solver-"
#   player-*          — any group whose name starts with "player-"
# Arbitrary group names are still rejected, so the maintenance-bot offset
# trap in "Couche d'oubli" keeps working — but players are no longer walled
# off for picking their own (solver-/player- prefixed) group id.
set -e

BROKER="${KAFKA_BOOTSTRAP:-redpanda:9092}"
ADMIN_HOST="${ADMIN_HOST:-redpanda:9644}"
PLAYER_USER="${PLAYER_USER:-player}"
PLAYER_PASSWORD="${PLAYER_PASSWORD:-camp2026}"

echo "[acl] Waiting for broker at $BROKER ..."
until rpk cluster info -X brokers="$BROKER" >/dev/null 2>&1; do
    sleep 3
done
echo "[acl] Broker ready."

echo "[acl] Creating SASL user '$PLAYER_USER' ..."
# rpk security user create exits non-zero if the user already exists;
# the '|| true' keeps the script running on re-provision.
rpk security user create "$PLAYER_USER" \
    --password "$PLAYER_PASSWORD" \
    --mechanism scram-sha-256 \
    -X admin.hosts="$ADMIN_HOST" || true

echo "[acl] Granting full access to internal (no-auth) connections ..."
# No-auth INTERNAL connections get principal 'User:' (empty name) in Redpanda v24.
# Grant them all operations so seed, dashboard, and this provisioner work after
# player ACLs are in place.  Safe because the INTERNAL listener is never exposed.
for RESOURCE in --topic --group; do
    rpk security acl create \
        --allow-principal "User:" \
        --operation all \
        $RESOURCE '*' \
        -X brokers="$BROKER"
done
rpk security acl create \
    --allow-principal "User:" \
    --operation all \
    --cluster \
    -X brokers="$BROKER"

echo "[acl] Granting READ + DESCRIBE on topics prefixed 'camp.' ..."
rpk security acl create \
    --allow-principal "User:$PLAYER_USER" \
    --operation read,describe \
    --topic 'camp.' \
    --resource-pattern-type prefixed \
    -X brokers="$BROKER"

echo "[acl] Granting READ + DESCRIBE on named consumer groups ..."
# Exact-match groups: the planted maintenance-bot group, the dashboard SSE
# group, and the nanobot-relay group used by "L'offset se souvient".
for GROUP in maintenance-bot camp-dashboard nanobot-relay; do
    rpk security acl create \
        --allow-principal "User:$PLAYER_USER" \
        --operation read,describe \
        --group "$GROUP" \
        -X brokers="$BROKER"
done

echo "[acl] Granting READ + DESCRIBE on prefixed consumer groups (solver-, player-) ..."
# Players may use any group named solver-* or player-*. Arbitrary names still
# fail with GROUP_AUTHORIZATION_FAILED, but players who pick a sensible group
# id are no longer blocked for no visible reason.
for PREFIX in solver- player-; do
    rpk security acl create \
        --allow-principal "User:$PLAYER_USER" \
        --operation read,describe \
        --group "$PREFIX" \
        --resource-pattern-type prefixed \
        -X brokers="$BROKER"
done

echo "[acl] Granting DESCRIBE on cluster (needed for metadata bootstrap) ..."
rpk security acl create \
    --allow-principal "User:$PLAYER_USER" \
    --operation describe \
    --cluster \
    -X brokers="$BROKER"

echo "[acl] Provisioning complete. Active ACLs:"
rpk security acl list -X brokers="$BROKER"
