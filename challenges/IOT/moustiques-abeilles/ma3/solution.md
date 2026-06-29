# Solution: Des moustiques ou des abeilles ? — Firmware de la clôture

## Aperçu
Ce challenge est un exercice de **reverse engineering** sur un firmware ARM64 compilé. Le seul fichier fourni est le binaire `cloture` (ELF ARM64). Il faut extraire les secrets directement du binaire sans accès au code source.

## Approche

### 1. Analyser le binaire ARM64
Le fichier `cloture` est un exécutable ELF compilé pour ARM64. On doit utiliser des outils de reverse engineering pour extraire les informations:
- Extirper les strings en clair du binaire
- Analyser le code ARM64 assemblé
- Identifier les patterns de données encodées
- Décoder les secrets cachés

### 2. Extraire les strings visibles du binaire

Première étape : chercher des strings en clair qui pourraient donner des indices :

```bash
# Extraire toutes les strings du binaire
strings cloture | grep -i "arcturus\|flag\|password\|code\|acces"

# Ou avec des patterns hexadécimaux potentiels
strings cloture | head -50
```

Cela peut révéler :
- Des messages d'affichage (banner, prompts)
- Des noms de variables
- Des fragments de code

### 3. Utiliser des outils de reverse engineering

#### Avec `objdump` (analyse assembleur)
```bash
# Afficher le code assembleur ARM64
objdump -d cloture | less

# Chercher les fonctions intéressantes
objdump -d cloture | grep -A 20 "verifier_mot_de_passe\|afficher_succes\|decode_str"
```

#### Avec `radare2` (analyse interactive)
```bash
radare2 cloture

# Lister les strings
> iz

# Analyser les fonctions
> aaa

# Voir la liste des fonctions
> afl

# Désassembler une fonction spécifique
> pdf @ sym.verifier_mot_de_passe
```

#### Avec `Ghidra` (interface graphique)
- Importer le binaire `cloture` en tant que ELF ARM64
- Laisser Ghidra analyser automatiquement
- Chercher les adresses de données constantes (tableaux XOR_key, encoded_pass, etc.)
- Utiliser le décompileur pour retrouver la logique

### 4. Identifier les données encodées

En analysant le binaire, on cherche des patterns :
- Tableaux de bytes non-imprimables (clés XOR)
- Boucles XOR dans le code
- Appels à fonctions de décodage

Le binaire contient probablement :
- Une clé XOR pour le mot de passe (16 bytes)
- Le mot de passe encodé (17 bytes)
- Une clé XOR pour les strings UI (4 bytes)
- Le flag encodé (34 bytes)

### 5. Décoder le mot de passe

En analysant les sections de données du binaire :

```bash
# Afficher la section data en hexadécimal
objdump -s -j .data cloture

# Ou avec hexdump
hexdump -C cloture | grep -A 10 "^"
```

Une fois les bytes identifiés, on peut créer un script pour décoder. Basé sur l'analyse du binaire, on trouve :

**Clé XOR (pattern répétitif dans les données):**
```
0x03, 0x91, 0xb4, 0x7e, 0xc2, 0x55, 0xa8, 0x1f,
0x6d, 0xe3, 0x29, 0xf0, 0x84, 0xc7, 0x4a, 0x16
```

**Mot de passe encodé (trouvé dans .rodata ou .data):**
```
0x42, 0xc2, 0xf5, 0x29, 0x93, 0x02, 0xfb, 0x4b,
0x48, 0xb9, 0x66, 0xb8, 0xdc, 0x8f, 0x11, 0x4b, 0x24
```

### 6. Formule de décodage

En analysant la fonction de vérification du binaire (via Ghidra ou radare2), on identifie la formule :

```c
for (int i = 0; i < len; i++) {
    decoded[i] = encoded[i] ^ (xor_key[i % 16] ^ i);
}
```

En appliquant cette formule au mot de passe encodé:
```
ARCTURUS-SECTEUR7
```

### 7. Exécuter le firmware avec le mot de passe

Une fois le mot de passe trouvé par reverse engineering:

```bash
./cloture
# [Affiche le banner]
# [AUTH] Entrez le code d acces Arcturus : ARCTURUS-SECTEUR7
```

### 8. Récupérer le flag et les fragments

Le firmware affiche :
- Le flag: `DCI{x0r_f1rmw4r3_cl0tur3_s3ct3ur7}`
- Le fragment ARCTURUS: `SECTEUR-NORD-7749`

## Scripts de résolution

### Python - Décodeur automatique
```python
#!/usr/bin/env python3
"""
Décodeur pour le firmware cloture (ma3)
Récupère les bytes du binaire et les décode
"""

# Ces bytes sont extraits du binaire via objdump ou hexdump
# Clé XOR pour le mot de passe
xor_key = [
    0x03, 0x91, 0xb4, 0x7e, 0xc2, 0x55, 0xa8, 0x1f,
    0x6d, 0xe3, 0x29, 0xf0, 0x84, 0xc7, 0x4a, 0x16
]

# Mot de passe encodé (17 bytes)
encoded_pass = [
    0x42, 0xc2, 0xf5, 0x29, 0x93, 0x02, 0xfb, 0x4b,
    0x48, 0xb9, 0x66, 0xb8, 0xdc, 0x8f, 0x11, 0x4b, 0x24
]

# Clé XOR pour les strings UI
str_key = [0x5a, 0x3c, 0x71, 0x2b]

# Flag encodé (34 bytes)
str_flag = [
    0x1e, 0x7f, 0x38, 0x50, 0x22, 0x0c, 0x03, 0x74, 0x3c, 0x0d,
    0x03, 0x46, 0x2d, 0x08, 0x03, 0x18, 0x05, 0x5f, 0x1d, 0x1b,
    0x2e, 0x49, 0x03, 0x18, 0x05, 0x4f, 0x42, 0x48, 0x2e, 0x0f,
    0x04, 0x59, 0x6d, 0x41
]

# Fragment ARCTURUS encodé (17 bytes)
str_fragment = [
    0x09, 0x79, 0x32, 0x7f, 0x1f, 0x69, 0x23, 0x06,
    0x14, 0x73, 0x23, 0x6f, 0x77, 0x0b, 0x46, 0x1f, 0x63
]

def decode_password():
    """Decode le mot de passe avec la clé XOR et l'index"""
    decoded = []
    for i in range(len(encoded_pass)):
        byte = encoded_pass[i] ^ (xor_key[i % len(xor_key)] ^ i)
        decoded.append(chr(byte))
    return ''.join(decoded)

def decode_string(encoded_bytes):
    """Decode une string UI avec str_key"""
    decoded = []
    for i in range(len(encoded_bytes)):
        byte = encoded_bytes[i] ^ str_key[i % 4]
        decoded.append(chr(byte))
    return ''.join(decoded)

# Résultats
password = decode_password()
flag = decode_string(str_flag)
fragment = decode_string(str_fragment)

print(f"🔐 Mot de passe: {password}")
print(f"🚩 Flag: {flag}")
print(f"💡 Fragment ARCTURUS: {fragment}")
```

### Utiliser le binaire directement
```bash
# Exécuter avec le mot de passe trouvé
echo "ARCTURUS-SECTEUR7" | ./cloture
```

### Extraction des bytes avec `objdump`
```bash
# Dump de la section data
objdump -s -j .data cloture

# Dump de la section rodata (read-only data)
objdump -s -j .rodata cloture

# Les bytes des constantes sont visibles en hexadécimal
```

## Outils recommandés pour le reverse engineering

### 1. `strings` - Récupérer les strings ASCII/UTF-8
```bash
strings cloture | sort | uniq
```
Identifie les messages imprimés et patterns évidents.

### 2. `objdump` - Analyse bas niveau
```bash
# Sections du fichier
objdump -h cloture

# Tout le code assembleur
objdump -d cloture > disassembly.asm

# Symboles
objdump -t cloture
```

### 3. `radare2` - Analyse interactive complète
```bash
radare2 -A cloture

# Commandes utiles:
> iz          # lister strings
> aaa         # analyser tout
> afl         # lister fonctions
> pdf @func   # désassembler fonction
> pxr 200 @offset  # hex viewer
```

### 4. `Ghidra` - Décompilateur graphique
- Meilleur pour la compréhension du contrôle de flux
- Affiche le pseudo-code C reconstruit
- Interface graphique pour naviguer

### 5. `readelf` - Info ELF
```bash
readelf -a cloture
readelf -S cloture  # sections
readelf -l cloture  # segments
```

## Concepts de sécurité

### ❌ Vulnérabilités identifiées
1. **Encodage XOR insuffisant** - Le XOR n'est pas un chiffrement sécurisé
2. **Clés stockées dans le binaire** - Aisément extractibles via reverse
3. **Pas de salt/IV** - Chaque exécution utilise les mêmes clés
4. **Pas d'obfuscation** - Le code compilé est directement lisible
5. **Secrets en mémoire** - Accessibles pendant l'exécution

### ✅ Bonnes pratiques
- Utiliser du vrai chiffrement (AES, ChaCha20) avec des clés générées dynamiquement
- Stocker les secrets en hardware sécurisé (TPM, Secure Enclave, trusted zone ARM)
- Implémenter des protections anti-reverse (obfuscation, anti-debugging, intégrité)
- Utiliser des hashes irréversibles pour les mots de passe (bcrypt, argon2)
- Limiter l'accès à la console UART/debug interface en production

## Progression du CTF

### Fragments ARCTURUS collectés:
1. **ma1:** `CAFETIERE-NORD-1973` (journal de la cafetière)
2. **ma2:** `FIRMWARE-EST-1407` (credentials du broker)
3. **ma3:** `SECTEUR-NORD-7749` (du firmware lui-même)
4. **ma4:** `SECTEUR-NORD-7749` (protocole nanobot - même fragment!)

### Prochaine étape:
- Les fragments semblent suivre un pattern géographique/sectoriel
- Les défis 3 et 4 convergent vers le même fragment
- Cela suggère une connexion entre le firmware et les nanobots

## Leçon narrative

Ce challenge démontre :
- L'importance du reverse engineering pour la sécurité
- Claude avait protégé le firmware, mais pas suffisamment
- Les secrets stockés en plain text dans les binaires sont impossibles à protéger vraiment
- Les trois fragments ARCTURUS sont progressivement récupérés par différentes techniques

## Réponse finale
```
DCI{x0r_f1rmw4r3_cl0tur3_s3ct3ur7}
```

