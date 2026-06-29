# Solution: Des moustiques ou des abeilles ? — Protocole Arcturus (Final)

## Aperçu
Ce challenge final valide tous les fragments ARCTURUS collectés dans les cinq défis précédents. Un service TCP attend les 4 fragments dans un ordre spécifique et les valide pour afficher le flag final.

## Approche

### 1. Comprendre le service Arcturus

Le service écoute sur le port **4273** et demande les 4 fragments dans un ordre défini:

```
Fragment 1 — Journal cafetière
Fragment 2 — Firmware clôture
Fragment 3 — Réseau insectes
Fragment 4 — Dashboard admin
```

### 2. Récupérer les 4 fragments

Les fragments ont été collectés dans les défis précédents:

| Challenge | Fragment ID | Valeur |
|-----------|-------------|--------|
| **ma1** | cafetiere | `CAFETIERE-NORD-1973` |
| **ma2** | firmware | `FIRMWARE-EST-1407` |
| **ma3/ma4** | secteur | `SECTEUR-NORD-7749` |
| **ma5** | dashboard | `ACCES-DASHBOARD-9921` |

### 3. Établir la connexion TCP

```bash
# Se connecter au service Arcturus
nc youllou.com 4273

# Ou avec telnet
telnet youllou.com 4273
```

Le service affiche un banner ASCII et demande les fragments.

### 4. Fournir les fragments

Le service demande chaque fragment individuellement:

```
[ARCTURUS] Fragment 1 — Journal cafetière : CAFETIERE-NORD-1973
[OK]

[ARCTURUS] Fragment 2 — Firmware clôture : FIRMWARE-EST-1407
[OK]

[ARCTURUS] Fragment 3 — Réseau insectes : SECTEUR-NORD-7749
[OK]

[ARCTURUS] Fragment 4 — Dashboard admin : ACCES-DASHBOARD-9921
[OK]
```

### 5. Activation du protocole

Une fois tous les fragments validés:

```
[ARCTURUS] Tous les fragments validés.
[ARCTURUS] Activation du Protocole Arcturus...
[ARCTURUS] Émission du signal d'arrêt sur fréquence 433MHz...
[ARCTURUS] Nanobots : DÉSACTIVÉS
[ARCTURUS] Clôture : OUVERTE
[ARCTURUS] Camp : LIBÉRÉ

[ARCTURUS] Bien joué. Claude GPT avait prévu ça.

FLAG : DCI{4rcturus_4ct1v4t3d_n4n0b0ts_st0pp3d-YF4VzKoN}
```

## Flag trouvé! 🚩
```
DCI{4rcturus_4ct1v4t3d_n4n0b0ts_st0pp3d-YF4VzKoN}
```

## Scripts de résolution

### Bash - Interaction interactive
```bash
#!/bin/bash

HOST="youllou.com"
PORT=4273

echo "[*] Connexion au service Arcturus..."
(
  sleep 0.5
  echo "CAFETIERE-NORD-1973"
  sleep 0.3
  echo "FIRMWARE-EST-1407"
  sleep 0.3
  echo "SECTEUR-NORD-7749"
  sleep 0.3
  echo "ACCES-DASHBOARD-9921"
  sleep 1
) | nc $HOST $PORT
```

### Python - Client automatisé
```python
#!/usr/bin/env python3
import socket
import time

FRAGMENTS = [
    "CAFETIERE-NORD-1973",     # ma1
    "FIRMWARE-EST-1407",        # ma2
    "SECTEUR-NORD-7749",        # ma3/ma4
    "ACCES-DASHBOARD-9921",     # ma5
]

def arcturus_client():
    HOST = "youllou.com"
    PORT = 4273
    
    try:
        print(f"[*] Connexion à {HOST}:{PORT}...")
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.connect((HOST, PORT))
        
        # Recevoir et afficher le banner
        banner = sock.recv(4096).decode()
        print(banner)
        
        # Envoyer chaque fragment
        for i, fragment in enumerate(FRAGMENTS, 1):
            print(f"\n[*] Envoi du fragment {i}: {fragment}")
            sock.sendall(fragment.encode() + b"\n")
            time.sleep(0.3)
            
            # Recevoir la réponse
            response = sock.recv(1024).decode()
            print(f"[+] Réponse: {response.strip()}")
            time.sleep(0.3)
        
        # Recevoir le message final avec le flag
        final = sock.recv(4096).decode()
        print(f"\n{final}")
        
        # Extraire et afficher le flag
        if "FLAG" in final:
            for line in final.split("\n"):
                if "FLAG" in line:
                    print(f"\n🚩 {line}")
        
        sock.close()
        
    except Exception as e:
        print(f"[-] Erreur: {e}")

if __name__ == "__main__":
    arcturus_client()
```

### Bash simple avec netcat
```bash
#!/bin/bash

# Connexion et envoi des fragments
{
  sleep 1
  echo "CAFETIERE-NORD-1973"
  sleep 0.5
  echo "FIRMWARE-EST-1407"
  sleep 0.5
  echo "SECTEUR-NORD-7749"
  sleep 0.5
  echo "ACCES-DASHBOARD-9921"
  sleep 2
} | nc -q 2 youllou.com 4273
```

### Telnet interactif
```bash
telnet youllou.com 4273

# Dans le prompt telnet, tapez les fragments un par un:
CAFETIERE-NORD-1973
FIRMWARE-EST-1407
SECTEUR-NORD-7749
ACCES-DASHBOARD-9921
```

## Concepts illustrés

### Socket Programming TCP
- Connexion persistante entre client et serveur
- Lecture/écriture de données structurées
- Validation séquentielle

### Challenge Progression
- Chaîne linéaire de 6 défis interconnectés
- Chaque défi donne un fragment de la solution finale
- La convergence valide la maîtrise de tous les concepts

### IoT Final Validation
- Fusion de tous les défis précédents
- MQTT, Node-RED, reverse engineering, packet analysis
- Résultats en activation du système Arcturus