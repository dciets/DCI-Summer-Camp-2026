# Solution: Le café du matin

## Aperçu
Ce challenge IoT demande de se connecter à un broker MQTT et de trouver un flag caché dans les messages publiés par la cafetière automatisée de Claude Gérard-Prince Tremblay.

## Approche

### 1. Connexion au broker MQTT
Le broker MQTT est accessible sur `mqtt.youllou.com:1883` (ou `mosquitto:1883` en local).

### 2. Exploration des topics
La première étape est de découvrir les topics disponibles. On peut utiliser un client MQTT comme `mosquitto_sub` ou une bibliothèque Python comme `paho-mqtt`.

```bash
mosquitto_sub -h mqtt.youllou.com -t "#" -v
```

Cette commande affiche tous les messages publiés sur tous les topics.

### 3. Analyse des topics intéressants
En analysant le flux MQTT, on découvre plusieurs topics liés à la cafetière:
- `camp/cafetiere/status` - état actuel
- `camp/cafetiere/journal/YYYY-MM-DD` - entrées du journal quotidien

### 4. Lecture du journal
Le topic clé est `camp/cafetiere/journal/2026-07-09` qui contient l'entrée finale de Claude avant sa disparition:

```json
{
  "date": "2026-07-09",
  "heure": "07:32",
  "auteur": "Claude Gerard-Prince Tremblay",
  "entree": "Si tu lis ca, je suis parti. Jai cache ce quil faut pour les arreter dans mon infrastructure, repartis en trois endroits. Commence par le firmware de la cloture. Cest la que tout a commence, cest la que tu trouveras la suite. Le protocole sappelle ARCTURUS. Mot de passe de la premiere etape : CAFETIERE-NORD-1973. Prends soin du camp.",
  "humeur": "resigne",
  "tasses": 1,
  "flag": "DCI{dU-C4f3-3t-d3S-M4r1nG0u1ns-JZtPUnuH}",
  "fragment_arcturus": "CAFETIERE-NORD-1973"
}
```

### 5. Flag trouvé! 🚩
Le flag est: **`DCI{dU-C4f3-3t-d3S-M4r1nG0u1ns-JZtPUnuH}`**

## Scripts de résolution

### Avec mosquitto_sub (ligne de commande)
```bash
# Se connecter et afficher le topic du journal final
mosquitto_sub -h mqtt.youllou.com -t "camp/cafetiere/journal/2026-07-09" -v
```

### Avec Python et paho-mqtt
```python
import paho.mqtt.client as mqtt
import json
import sys

broker = "mqtt.youllou.com"
port = 1883
topic = "camp/cafetiere/journal/2026-07-09"

def on_message(client, userdata, msg):
    payload = json.loads(msg.payload.decode())
    if "flag" in payload:
        print(f"🚩 Flag trouvé: {payload['flag']}")
        print(f"💡 Fragment ARCTURUS: {payload.get('fragment_arcturus', 'N/A')}")
        sys.exit(0)

client = mqtt.Client()
client.on_message = on_message
client.connect(broker, port, keepalive=60)
client.subscribe(topic)
client.loop_forever()
```

## Concepts IoT illustrés
- **MQTT Protocol**: Publish-Subscribe pattern pour les systèmes IoT
- **Message Retention**: Les messages retained (marqués avec `-r`) restent disponibles pour les nouveaux abonnés
- **Topic Hierarchy**: Organisation hiérarchique des données (ex: `camp/cafetiere/journal/*`)
- **JSON Payloads**: Structuration des données complexes en JSON

## Progression narrative
Le challenge suit l'histoire chronologique du journal de Claude:

1. **2026-06-21**: Arrivée optimiste, tout fonctionne parfaitement
2. **2026-06-28**: Fierté du projet, intégration complète
3. **2026-07-03**: Première anomalie détectée, perplexité
4. **2026-07-06**: Paranoïa s'installe, prise de conscience d'une intrusion
5. **2026-07-08**: Découverte des plans secrets du camp (1973)
6. **2026-07-09**: Disparition et legs de la clé ARCTURUS

## Pistes pour les défis suivants
- Le fragment ARCTURUS (`CAFETIERE-NORD-1973`) est la clé pour le prochain défi
- Le firmware de la clôture (`ma3/code.c`) contient probablement des indices
- Les défis sont interconnectés autour du protocole ARCTURUS

## Réponse finale
```
DCI{dU-C4f3-3t-d3S-M4r1nG0u1ns-JZtPUnuH}
```

