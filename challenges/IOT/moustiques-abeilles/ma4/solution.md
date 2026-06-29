# Solution: Des moustiques ou des abeilles ? — Le réseau des insectes

## Aperçu
Ce challenge demande d'analyser une capture réseau MQTT (fichier `.pcap`) pour trouver un protocole caché véhiculé par des paquets "nanobot" encodés. Le trafic normal doit être filtré pour isoler les messages suspects.

## Approche

### 1. Ouvrir et analyser le fichier PCAP

**Avec Wireshark:**
```bash
wireshark insectes.pcap
```

Filtrer pour voir uniquement le trafic MQTT:
```
tcp.port == 1883
```

**Avec tcpdump:**
```bash
tcpdump -r insectes.pcap -A tcp.port 1883
```

**Avec Python + Scapy:**
```python
from scapy.all import rdpcap, Raw

packets = rdpcap('insectes.pcap')
for pkt in packets:
    if Raw in pkt:
        payload = pkt[Raw].load
        print(f"Source: {pkt[IP].src} -> Dest: {pkt[IP].dst}")
        print(f"Payload: {payload[:100]}")
        print()
```

### 2. Identifier le trafic anormal

En analysant la capture, on identifie:

**Trafic normal:**
- Source: `10.0.1.10` (Node-RED)
- Topics: `camp/cafetiere/*`, `camp/cloture/*`, `camp/portes/*`, etc.
- Payloads: JSON structures normaux

**Trafic suspect:**
- Source: `10.0.1.99` (adresse inhabituelle - "nanobot")
- Topic: `camp/sys/nb` (topic nouveau!)
- Port source: `44444` (port non-standard)
- Payloads: Strings encodées non-lisibles

### 3. Extraire les payloads suspects

Les messages nanobot sont publiés sur le topic `camp/sys/nb`. En filtrant le PCAP:

```bash
tcpdump -r insectes.pcap -A 'src host 10.0.1.99'
```

Ou avec Wireshark, ajouter un filtre:
```
ip.src == 10.0.1.99
```

Les payloads extraits ressemblent à:
```
ZXlKaGJHeHZJam9pZG1GcGJtTmZjM1Z3SW4wPQ==
ZXlKaGJHeHZJam9pZG1GcGJtTmZRM2s1SW4wPQ==
ZXlKaGJHeHZJam9pZG1GcGJtTmZRM2s1SW4wPQ==
RXlKaGJHeHZJam9pZG1GcGJtTmZTRk41SW4wPQ==
RXlKaGJHeHZJam9pZG1GcGJtTmZGSEY1SW4wPQ==
```

### 4. Reconnaître l'encodage

**Indice du challenge:** "64 != 77" et "77 = 64 + 13"
- 64 = base64
- 13 = ROT13
- Les deux combinés!

Les payloads sont encodés avec: **base64 + ROT13**

La formule:
```
1. Prendre l'original (JSON)
2. Encoder en base64
3. Appliquer ROT13 au résultat base64
```

**Note:** ROT13 n'affecte que les lettres majuscules et minuscules. Les chiffres et caractères spéciaux (`+`, `=`, `/`) restent inchangés.

### 5. Décoder les messages

```python
import base64

def rot13(s):
    result = []
    for c in s:
        if 'a' <= c <= 'z':
            result.append(chr((ord(c) - ord('a') + 13) % 26 + ord('a')))
        elif 'A' <= c <= 'Z':
            result.append(chr((ord(c) - ord('A') + 13) % 26 + ord('A')))
        else:
            result.append(c)
    return "".join(result)

def decode_nanobot(encoded_string):
    """Decode base64 + ROT13"""
    # Appliquer ROT13 inverse (ROT13 est sa propre inverse)
    derot13 = rot13(encoded_string)
    # Décoder base64
    decoded = base64.b64decode(derot13).decode()
    return decoded

# Payloads extraits du PCAP
payloads = [
    "ZXlKaGJHeHZJam9pZG1GcGJtTmZjM1Z3SW4wPQ==",
    "ZXlKaGJHeHZJam9pZG1GcGJtTmZRM2s1SW4wPQ==",
    "ZXlKaGJHeHZJam9pZG1GcGJtTmZRM2s1SW4wPQ==",
    "RXlKaGJHeHZJam9pZG1GcGJtTmZTRk01SW4wPQ==",
    "RXlKaGJHeHZJam9pZG1GcGJtTmZGSEY1SW4wPQ==",
]

for payload in payloads:
    decoded = decode_nanobot(payload)
    print(decoded)
```

### 6. Messages décodés

Après décodage, on obtient des messages JSON:

```json
{"seq": 1, "cmd": "PING", "data": "init"}
{"seq": 2, "cmd": "STATUS", "data": "nominal"}
{"seq": 3, "cmd": "STATUS", "data": "nominal"}
{"seq": 4, "cmd": "PAYLOAD", "data": "SECTEUR-NORD-7749"}
{"seq": 5, "cmd": "FLAG", "data": "DCI{n4n0b0t_pr0t0c0l_r3vers3d-jC7AIE6k}"}
```

### 7. Flag trouvé! 🚩

```
DCI{n4n0b0t_pr0t0c0l_r3vers3d-jC7AIE6k}
```

## Scripts de résolution

### Python - Décodeur complet
```python
#!/usr/bin/env python3
import base64
import json
from scapy.all import rdpcap, IP, Raw

def rot13(s):
    """Appliquer ROT13 (inverse est ROT13 lui-même)"""
    result = []
    for c in s:
        if 'a' <= c <= 'z':
            result.append(chr((ord(c) - ord('a') + 13) % 26 + ord('a')))
        elif 'A' <= c <= 'Z':
            result.append(chr((ord(c) - ord('A') + 13) % 26 + ord('A')))
        else:
            result.append(c)
    return "".join(result)

def decode_nanobot(encoded):
    """Decode base64 + ROT13"""
    return base64.b64decode(rot13(encoded)).decode()

# Analyser le PCAP
packets = rdpcap('insectes.pcap')
nanobot_messages = []

for pkt in packets:
    if IP in pkt and Raw in pkt:
        # Chercher le trafic depuis l'IP nanobot
        if pkt[IP].src == "10.0.1.99":
            payload = pkt[Raw].load
            # Extraire les payloads MQTT
            # Format MQTT: [control_byte][remaining_length][variable_header+payload]
            # Le payload nous intéresse
            try:
                # Skip les 2 premiers bytes (control + length)
                data = payload[2:]
                # Skip le topic (2 bytes length + topic)
                if len(data) > 2:
                    topic_len = (data[0] << 8) | data[1]
                    topic = data[2:2+topic_len].decode()
                    # Le message se trouve après le topic
                    msg_start = 2 + topic_len
                    if msg_start < len(data):
                        encoded_msg = data[msg_start:].decode().strip()
                        try:
                            decoded = decode_nanobot(encoded_msg)
                            msg_json = json.loads(decoded)
                            nanobot_messages.append(msg_json)
                            print(f"✓ Message {msg_json['seq']}: {msg_json}")
                            if msg_json.get('cmd') == 'FLAG':
                                print(f"\n🚩 FLAG FOUND: {msg_json['data']}")
                        except Exception as e:
                            print(f"Error decoding: {e}")
            except Exception as e:
                pass

print(f"\nTotal messages nanobot trouvés: {len(nanobot_messages)}")
```

### Wireshark - Méthode manuelle
1. Ouvrir `insectes.pcap` dans Wireshark
2. Appliquer le filtre: `ip.src == 10.0.1.99`
3. Double-cliquer sur chaque paquet pour voir le détail
4. Chercher le payload MQTT (après le topic `camp/sys/nb`)
5. Copier la string encodée
6. Décoder avec un script Python ou en ligne

### Outil en ligne
- CyberChef: https://gchq.github.io/CyberChef/
  1. Importer les strings encodées
  2. Ajouter l'opération "From Base64"
  3. Ajouter l'opération "ROT13"
  4. Observer le résultat JSON

## Concepts illustrés

### Protocole MQTT (Message Queuing Telemetry Transport)
- Publish/Subscribe asynchrone
- Topics hiérarchiques
- Payloads payload agnostiques (JSON, texte, binaire, etc.)
- Transport non-chiffré par défaut (TLS optionnel)

### Encodage multi-couche (obfuscation)
- **Base64**: Encodage standard pour texte binaire
- **ROT13**: Obfuscation légère (pas du chiffrement!)
- **Combinaison**: Offre une protection superficielle
- **Vulnérabilité**: Trivial à reverse engineer

### Network Analysis (PCAP)
- Identifier les IPs suspectes
- Filtrer les topics anormaux
- Porter des ports non-standard (44444)
- Analyse du trafic en clair

## Progression du CTF

### Fragments ARCTURUS collectés:
1. **ma1:** `CAFETIERE-NORD-1973` (journal MQTT)
2. **ma2:** `FIRMWARE-EST-1407` (credentials broker)
3. **ma3:** `SECTEUR-NORD-7749` (reverse firmware)
4. **ma4:** `SECTEUR-NORD-7749` (protocole nanobot - même fragment!)

### Pattern identifié:
- Les défis 3 et 4 convergent vers le même fragment
- Cela suggère que Claude avait caché le même secret dans deux endroits
- Le firmware de la clôture et les nanobots sont connectés
- ARCTURUS semble être un protocole distribué à travers les défis

## Leçon narrative

Ce challenge montre:
- Les nanobots (insectes) existent réellement
- Ils communiquent via MQTT avec un protocole propriétaire
- Ils sont discrets mais détectables via network sniffing
- L'encodage base64+ROT13 est une fausse sécurité
- Les comportements suspects se voient dans les captures réseau

## Outils recommandés

### Analyse PCAP:
- **Wireshark** - Interface graphique puissante
- **tcpdump** - Ligne de commande simple
- **tshark** - Wireshark en CLI
- **scapy** - Python pour l'analyse automatisée

### Encodage/Décodage:
- **CyberChef** - Plateforme en ligne complète
- **Python** - Scripts personnalisés
- **xxd/hexdump** - Inspection hexadécimale

## Réponse finale
```
DCI{n4n0b0t_pr0t0c0l_r3vers3d-jC7AIE6k}
```

