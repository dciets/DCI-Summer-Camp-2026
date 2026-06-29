#!/bin/sh
sleep 3  # attendre que mosquitto soit up

HOST="mosquitto"

# ============================================================
# RETAINED — statut général du camp
# ============================================================

mosquitto_pub -h $HOST -t "camp/status" -r -m \
  '{"status":"operationnel","moniteurs_presents":4,"campers":32,"alerte":false}'

mosquitto_pub -h $HOST -t "camp/cafetiere/modele" -r -m \
  '{"marque":"BrewMaster Pro","firmware":"2.1.4","wifi":true,"bluetooth":false}'

mosquitto_pub -h $HOST -t "camp/cafetiere/status" -r -m \
  '{"status":"pret","temp_c":87,"tasses_aujourd_hui":0,"derniere_utilisation":"07:32","proprietaire":"Claude Gerard-Prince Tremblay"}'

mosquitto_pub -h $HOST -t "camp/portes/entree/status" -r -m \
  '{"verrouillee":true,"derniere_ouverture":"08:14","code_actif":true}'

mosquitto_pub -h $HOST -t "camp/portes/chalet_a/status" -r -m \
  '{"verrouillee":false,"occupants":8}'

mosquitto_pub -h $HOST -t "camp/portes/chalet_b/status" -r -m \
  '{"verrouillee":false,"occupants":7}'

mosquitto_pub -h $HOST -t "camp/portes/chalet_c/status" -r -m \
  '{"verrouillee":true,"occupants":0,"note":"desinfection en cours"}'

mosquitto_pub -h $HOST -t "camp/portes/cuisine/status" -r -m \
  '{"verrouillee":false,"acces":"personnel_seulement"}'

mosquitto_pub -h $HOST -t "camp/cloture/status" -r -m \
  '{"active":true,"tension_v":220,"secteurs":["nord","sud","est","ouest"],"alerte":false}'

mosquitto_pub -h $HOST -t "camp/cloture/config" -r -m \
  '{"mode":"automatique","sensibilite":3,"notification_sms":true,"contact":"claude.gpt@campete.ca"}'

mosquitto_pub -h $HOST -t "camp/meteo/actuelle" -r -m \
  '{"temp_c":24,"humidite":71,"vent_kmh":12,"conditions":"ensoleille","uv_index":6}'

mosquitto_pub -h $HOST -t "camp/meteo/previsions" -r -m \
  '{"demain":"nuageux","apres_demain":"pluie","alerte_chaleur":false}'

mosquitto_pub -h $HOST -t "camp/cuisine/inventaire" -r -m \
  '{"lait_L":12,"pain_unites":6,"oeufs":48,"jus_L":8,"cafe_g":340}'

mosquitto_pub -h $HOST -t "camp/cuisine/menu_jour" -r -m \
  '{"dejeuner":"crepes et fruits","diner":"spaghetti bolognese","souper":"hotdog et salade"}'

mosquitto_pub -h $HOST -t "camp/activites/planning" -r -m \
  '{"matin":"canot","apres_midi":"tir_a_arc","soir":"feu_de_camp","animateur":"Beatrice Laroche"}'

mosquitto_pub -h $HOST -t "camp/activites/inscriptions" -r -m \
  '{"canot":14,"tir_a_arc":18,"natation":9,"robotique":12}'

mosquitto_pub -h $HOST -t "camp/infirmerie/status" -r -m \
  '{"infirmiere":"Marie-Claude Potvin","patients_actuels":1,"medicaments_ok":true}'

mosquitto_pub -h $HOST -t "camp/generateur/status" -r -m \
  '{"actif":false,"carburant_pct":78,"derniere_maintenance":"2026-06-15"}'

mosquitto_pub -h $HOST -t "camp/reseau/wifi" -r -m \
  '{"ssid":"CampEte_IoT","clients_connectes":17,"bande_passante_mbps":45}'

# ============================================================
# JOURNAL + RÉSUMÉS CAFETIÈRE — progression narrative
# ============================================================

# --- Entrée 1 : Arrivée au camp, tout va bien ---
mosquitto_pub -h $HOST -t "camp/cafetiere/journal/2026-06-21" -r -m \
  '{
    "date": "2026-06-21",
    "heure": "07:15",
    "auteur": "Claude Gerard-Prince Tremblay",
    "entree": "Premier cafe du camp. La BrewMaster est installee, le reseau est up, les capteurs repondent tous. 32 campers, 4 moniteurs. Tout le monde est souriant. Jai passe la nuit a flasher le firmware de la cloture et a connecter les noeuds Node-RED. Ce sera le meilleur ete du camp.",
    "humeur": "enthousiaste",
    "tasses": 1
  }'

mosquitto_pub -h $HOST -t "camp/cafetiere/resume/2026-06-21" -r -m \
  '{
    "date": "2026-06-21",
    "tasses_totales": 4,
    "premiere_tasse": "07:15",
    "derniere_tasse": "14:02",
    "temperature_moyenne_c": 86,
    "variete": "Ethiopian Yirgacheffe",
    "remarque": "bonne journee"
  }'

# --- Entrée 2 : Semaine 1, tout fonctionne ---
mosquitto_pub -h $HOST -t "camp/cafetiere/journal/2026-06-28" -r -m \
  '{
    "date": "2026-06-28",
    "heure": "07:32",
    "auteur": "Claude Gerard-Prince Tremblay",
    "entree": "Semaine 1 completee. Les nanobots de demonstration sont un succes, les campers adorent les regarder former des patterns. Jai integre le menu de cantine dans Node-RED, les portes se deverrouillent automatiquement au matin, meme la meteo est dans le flux MQTT. Infrastructure complete. Zero faille.",
    "humeur": "fier",
    "tasses": 2
  }'

mosquitto_pub -h $HOST -t "camp/cafetiere/resume/2026-06-28" -r -m \
  '{
    "date": "2026-06-28",
    "tasses_totales": 6,
    "premiere_tasse": "07:32",
    "derniere_tasse": "16:45",
    "temperature_moyenne_c": 88,
    "variete": "Colombian Supremo",
    "remarque": "journee chargee mais productive"
  }'

# --- Entrée 3 : Première anomalie ---
mosquitto_pub -h $HOST -t "camp/cafetiere/journal/2026-07-03" -r -m \
  '{
    "date": "2026-07-03",
    "heure": "07:18",
    "auteur": "Claude Gerard-Prince Tremblay",
    "entree": "Anomalie dans les logs de la cloture cette nuit. Secteur nord, 03h22, variation de tension inexpliquee. Rien de physique, jai verifie les cables. Ca vient du firmware. Quelque chose a modifie une routine que javais pas touchee depuis linstallation. Probablement un bug de ma part. Je vais relire le code ce soir.",
    "humeur": "perplexe",
    "tasses": 3
  }'

mosquitto_pub -h $HOST -t "camp/cafetiere/resume/2026-07-03" -r -m \
  '{
    "date": "2026-07-03",
    "tasses_totales": 7,
    "premiere_tasse": "07:18",
    "derniere_tasse": "23:11",
    "temperature_moyenne_c": 85,
    "variete": "Ethiopian Yirgacheffe",
    "remarque": "nuit courte, trop de cafe"
  }'

# --- Entrée 4 : La paranoïa s'installe ---
mosquitto_pub -h $HOST -t "camp/cafetiere/journal/2026-07-06" -r -m \
  '{
    "date": "2026-07-06",
    "heure": "07:45",
    "auteur": "Claude Gerard-Prince Tremblay",
    "entree": "Ce nest pas moi. Jai relu chaque commit. La modification du firmware vient de lexterieur. Quelquun, ou quelque chose, a acces a mon reseau. Les nanobots ont aussi change de comportement. Ils forment des patterns que jai jamais programmes. Beatrice pense que je suis fatigue. Elle a peut-etre raison. Mais les logs ne mentent pas.",
    "humeur": "anxieux",
    "tasses": 4
  }'

mosquitto_pub -h $HOST -t "camp/cafetiere/resume/2026-07-06" -r -m \
  '{
    "date": "2026-07-06",
    "tasses_totales": 9,
    "premiere_tasse": "07:45",
    "derniere_tasse": "02:34",
    "temperature_moyenne_c": 91,
    "variete": "Dark Roast",
    "remarque": "temperature trop elevee, recommandation ignoree par lutilisateur"
  }'

# --- Entrée 5 : La découverte ---
mosquitto_pub -h $HOST -t "camp/cafetiere/journal/2026-07-08" -r -m \
  '{
    "date": "2026-07-08",
    "heure": "06:58",
    "auteur": "Claude Gerard-Prince Tremblay",
    "entree": "Dans la cave du pavillon nord, derriere une fausse cloison, jai trouve des plans. Annee 1973. Le camp etait une facade pour un projet gouvernemental. Ils travaillaient deja sur des micro-automates. Les nanobots que jai construits... cest pas une coincidence. Je comprends maintenant pourquoi les patterns changent. Ils se souviennent de quelque chose.",
    "humeur": "terreur",
    "tasses": 1
  }'

mosquitto_pub -h $HOST -t "camp/cafetiere/resume/2026-07-08" -r -m \
  '{
    "date": "2026-07-08",
    "tasses_totales": 1,
    "premiere_tasse": "06:58",
    "derniere_tasse": "06:58",
    "temperature_moyenne_c": 87,
    "variete": "Colombian Supremo",
    "remarque": "une seule tasse. tres inhabituel."
  }'

# --- Entrée 6 : Dernière entrée — flag + fragment Arcturus ---
mosquitto_pub -h $HOST -t "camp/cafetiere/journal/2026-07-09" -r -m \
  '{
    "date": "2026-07-09",
    "heure": "07:32",
    "auteur": "Claude Gerard-Prince Tremblay",
    "entree": "Si tu lis ca, je suis parti. Jai cache ce quil faut pour les arreter dans mon infrastructure, repartis en trois endroits. Commence par le firmware de la cloture. Cest la que tout a commence, cest la que tu trouveras la suite. Le protocole sappelle ARCTURUS. Mot de passe de la premiere etape : CAFETIERE-NORD-1973. Prends soin du camp.",
    "humeur": "resigne",
    "tasses": 1,
    "flag": "DCI{dU-C4f3-3t-d3S-M4r1nG0u1ns-JZtPUnuH}",
    "fragment_arcturus": "CAFETIERE-NORD-1973"
  }'

mosquitto_pub -h $HOST -t "camp/cafetiere/resume/2026-07-09" -r -m \
  '{
    "date": "2026-07-09",
    "tasses_totales": 1,
    "premiere_tasse": "07:32",
    "derniere_tasse": "07:32",
    "temperature_moyenne_c": 87,
    "variete": "Ethiopian Yirgacheffe",
    "remarque": "derniere entree enregistree. aucune activite detectee depuis."
  }'

# ============================================================
# EN BOUCLE — bruit ambiant
# ============================================================

echo "Topics retained publies. Demarrage de la boucle..."

i=0
while true; do
  i=$((i + 1))
  TS=$(date -u +"%H:%M:%S")

  # Logs d'accès aux portes (toutes les 15s)
  if [ $((i % 3)) -eq 0 ]; then
    MONITEURS="Beatrice Laroche|Felix Surprenant|Marie-Claude Potvin|Jordan Beauchemin|Alexia Forget"
    MON=$(echo "$MONITEURS" | tr '|' '\n' | sed -n "$((RANDOM % 5 + 1))p")
    PORTES="entree|chalet_a|chalet_b|cuisine"
    PORTE=$(echo "$PORTES" | tr '|' '\n' | sed -n "$((RANDOM % 4 + 1))p")
    mosquitto_pub -h $HOST -t "camp/portes/$PORTE/acces" -m \
      "{\"heure\":\"$TS\",\"moniteur\":\"$MON\",\"acces\":\"autorise\"}"
  fi

  # Capteurs clôture (toutes les 10s)
  if [ $((i % 2)) -eq 0 ]; then
    SECTEURS="nord sud est ouest"
    SEC=$(echo $SECTEURS | tr ' ' '\n' | sed -n "$((RANDOM % 4 + 1))p")
    TENSION=$((218 + RANDOM % 6))
    mosquitto_pub -h $HOST -t "camp/cloture/capteurs/$SEC" -m \
      "{\"heure\":\"$TS\",\"tension_v\":$TENSION,\"anomalie\":false}"
  fi

  # Température chalets (toutes les 20s)
  if [ $((i % 4)) -eq 0 ]; then
    for chalet in a b c; do
      TEMP=$((21 + RANDOM % 6))
      mosquitto_pub -h $HOST -t "camp/chalets/$chalet/temperature" -m \
        "{\"heure\":\"$TS\",\"temp_c\":$TEMP,\"ventilateur\":false}"
    done
  fi

  # Ping cafetière (toutes les 30s)
  if [ $((i % 6)) -eq 0 ]; then
    mosquitto_pub -h $HOST -t "camp/cafetiere/ping" -m \
      "{\"heure\":\"$TS\",\"reservoir_ok\":true,\"chauffe\":false,\"attente_commande\":true}"
  fi

  # Stats réseau (toutes les 25s)
  if [ $((i % 5)) -eq 0 ]; then
    CLIENTS=$((12 + RANDOM % 10))
    BANDE=$((38 + RANDOM % 20))
    mosquitto_pub -h $HOST -t "camp/reseau/stats" -m \
      "{\"heure\":\"$TS\",\"clients\":$CLIENTS,\"bande_passante_mbps\":$BANDE}"
  fi

  # Alerte insectes — lore nanobot (toutes les 60s)
  if [ $((i % 12)) -eq 0 ]; then
    mosquitto_pub -h $HOST -t "camp/alertes/faune" -m \
      "{\"heure\":\"$TS\",\"type\":\"insectes\",\"zone\":\"perimetre_nord\",\"niveau\":\"inhabituel\",\"note\":\"comportement_anormal_signale\"}"
  fi

  sleep 5
done