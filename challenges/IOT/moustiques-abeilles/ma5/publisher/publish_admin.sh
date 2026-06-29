#!/bin/sh
sleep 5

HOST="mosquitto-admin"
USER="cgptremblay"
PASS="ACCES-DASHBOARD-9921"

echo "Publisher admin démarré..."

while true; do
  TS=$(date -u +"%Y-%m-%dT%H:%M:%SZ")

  mosquitto_pub -h $HOST -p 1883 -u $USER -P $PASS \
    -t "camp/admin/arcturus" -r -m \
    "{
      \"timestamp\": \"$TS\",
      \"niveau\": \"confidentiel\",
      \"message\": \"Protocole Arcturus — phase finale. Tous les fragments sont requis.\",
      \"fragment_arcturus\": \"ACCES-DASHBOARD-9921\",
      \"flag\": \"DCI{n0d3r3d_4dm1n_t0_mqtt_pwn3d-hrvX4gsD}\"
    }"

  sleep 300
done
