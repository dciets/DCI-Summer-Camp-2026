#!/bin/sh
sleep 10  # attendre que HiveMQ soit up

HOST="hivemq"
PORT="1883"
USER="arcturus"
PASS="FIRMWARE-EST-1407"

echo "Connexion au broker securise..."

while true; do
  TS=$(date -u +"%Y-%m-%dT%H:%M:%SZ")

  # Rapport système normal — publié toutes les 15 min
  mosquitto_pub -h $HOST -p $PORT -u $USER -P $PASS \
    -t "camp/system/rapport" -r -m \
    "{
      \"timestamp\": \"$TS\",
      \"cafetiere\": \"ok\",
      \"cloture\": \"ok\",
      \"portes\": \"ok\",
      \"nanobots\": \"nominal\",
      \"auteur\": \"nodered-arcturus\"
    }"

  # Topic de diagnostic — contient le flag
  mosquitto_pub -h $HOST -p $PORT -u $USER -P $PASS \
    -t "camp/system/diagnostic" -r -m \
    "{
      \"timestamp\": \"$TS\",
      \"module\": \"arcturus-watchdog\",
      \"statut\": \"actif\",
      \"note\": \"Si tu lis ca, tu as trouve les credentials. Prochaine etape : le firmware.\",
      \"fragment_arcturus\": \"FIRMWARE-EST-1407\",
      \"flag\": \"DCI{n0d3_r3d_cr3ds_1n_pl41n_s1ght-WejpX5aA}\"
    }"

  # meta track
  mosquitto_pub -h $HOST -p $PORT -u CAFETIERE-NORD-1973 -P FIRMWARE-EST-1407 \
    -t "camp/system/meta" -r -m \
    "{
      \"timestamp\": \"$TS\",
      \"event\": \"META\",
      \"auteur\": \"CGPT\"
      \"flag\": \"DCI{???MQ77H4CK3R219287310???}\"
      \"note\": \"J'ai trouvé quelque chose ! Ma mémoire flanche je me souviens même plus de ce que j'ai manger à midi... Je ne peux pas me permettre de donner toutes les informations ici. Trop risqué. Ils le savent. Ils me regardent. J'ai crée mon compte. Mot (de passe) caché à l'envers dans le journal\"
    }"
  sleep 900
done
