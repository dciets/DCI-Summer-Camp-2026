# Solution: Node-RED à l'abandon

## Aperçu
Ce challenge demande de trouver les credentials d'un broker MQTT sécurisé en analysant un flow Node-RED exporté. Les credentials sont stockés en plain text dans le JSON du flow.

## Approche

### 1. Analyser le fichier flows.json
Le fichier `flows.json` contient la configuration complète du système Node-RED automatisé par Claude. Contrairement aux apparences, les credentials sont sauvegardées dans ce fichier.

### 2. Chercher les objets mqtt-broker
Dans un flow Node-RED, les brokers MQTT sont définis comme des objets de type `"mqtt-broker"`. Chaque broker contient:
- `name` - Le nom du broker
- `broker` - L'adresse du serveur
- `port` - Le port MQTT
- `clientid` - L'identifiant client
- `credentials` - Les identifiants (user et password)

### 3. Identifier les deux brokers

En analysant `flows.json`, on trouve deux brokers définis:

**Broker 1 - Public (ligne ~265):**
```json
{
  "id": "broker-public",
  "type": "mqtt-broker",
  "name": "Broker public camp",
  "broker": "localhost",
  "port": "1883",
  "clientid": "nodered-camp",
  "credentials": {}
}
```
Pas de credentials (broker public).

**Broker 2 - Sécurisé Arcturus (ligne ~276):**
```json
{
  "id": "broker-arcturus",
  "type": "mqtt-broker",
  "name": "Broker sécurisé — système interne",
  "broker": "localhost",
  "port": "8884",
  "clientid": "nodered-arcturus",
  "credentials": {
    "user": "arcturus",
    "password": "FIRMWARE-EST-1407"
  }
}
```

### 4. Extraire les credentials
Les credentials du broker sécurisé sont:
- **Username:** `arcturus`
- **Password:** `FIRMWARE-EST-1407`

### 5. Se connecter au broker sécurisé
Avec ces credentials, on peut se connecter au broker sur le port 8884:

```bash
mosquitto_sub -h nodered.youllou.com -p 8884 -u arcturus -P "FIRMWARE-EST-1407" -t "camp/system/diagnostic" -v
```

### 6. Lire le message du topic diagnostic
En se connectant au broker avec les bonnes credentials, on peut lire le topic `camp/system/diagnostic` qui contient:

```json
{
  "timestamp": "...",
  "module": "arcturus-watchdog",
  "statut": "actif",
  "note": "Si tu lis ca, tu as trouve les credentials. Prochaine etape : le firmware.",
  "fragment_arcturus": "FIRMWARE-EST-1407",
  "flag": "DCI{n0d3_r3d_cr3ds_1n_pl41n_s1ght-WejpX5aA}"
}
```

## Flag trouvé! 🚩
```
DCI{n0d3_r3d_cr3ds_1n_pl41n_s1ght-WejpX5aA}
```

## Leçons de sécurité

### ❌ Erreurs de sécurité identifiées

1. **Credentials en plain text dans le JSON**
   - Les exports Node-RED contiennent les credentials non chiffrés
   - Risque critique si le fichier est partagé ou versionné

2. **Port standard MQTT sans TLS**
   - Le port 8884 est utilisé mais sans TLS (`"usetls": false`)
   - Les credentials et données transitent en plain text

3. **Commentaire révélateur**
   - Le commentaire `// MODIFIÉ PAR PROCESSUS INCONNU — 2026-07-09 03:22:07` indique une modification suspecte
   - Cela attire l'attention du chercheur sur le moment exact où le système a été compromis

### ✅ Bonnes pratiques

- Utiliser des variables d'environnement pour les secrets
- Chiffrer les credentials avec TLS/SSL
- Jamais commiter les fichiers de configuration avec credentials
- Utiliser `.gitignore` pour exclure les fichiers sensibles
- Implémenter une gestion des secrets (HashiCorp Vault, AWS Secrets Manager, etc.)

## Progression du CTF

### Fragment ARCTURUS collectés jusqu'à présent:
1. **ma1:** `CAFETIERE-NORD-1973` (trouvé dans le journal de la cafetière)
2. **ma2:** `FIRMWARE-EST-1407` (trouvé dans les credentials du broker)

### Prochaine étape:
- Le challenge ma3 (code.c) contient probablement le firmware de la clôture
- Il faut utiliser ces fragments pour progresser dans le protocole ARCTURUS

## Scripts pour résoudre

### Bash + mosquitto
```bash
# Connexion au broker sécurisé
mosquitto_sub -h nodered.youllou.com -p 8884 \
  -u arcturus \
  -P "FIRMWARE-EST-1407" \
  -t "camp/system/diagnostic" \
  -v
```

### Python + paho-mqtt
```python
import paho.mqtt.client as mqtt
import json

def on_connect(client, userdata, flags, rc):
    print(f"Connecté au broker (code: {rc})")
    client.subscribe("camp/system/diagnostic")

def on_message(client, userdata, msg):
    payload = json.loads(msg.payload.decode())
    if "flag" in payload:
        print(f"🚩 Flag: {payload['flag']}")
        print(f"💡 Fragment ARCTURUS: {payload.get('fragment_arcturus')}")

client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message

client.username_pw_set("arcturus", "FIRMWARE-EST-1407")
client.connect("nodered.youllou.com", 8884, keepalive=60)
client.loop_forever()
```

## Réponse finale
```
DCI{n0d3_r3d_cr3ds_1n_pl41n_s1ght}
```

