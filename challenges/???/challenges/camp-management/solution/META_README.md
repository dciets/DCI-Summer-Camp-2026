# Meta-track easter egg — Camp Maintenance 1

> **For organizers only.** This is not part of the "Signal Brut" challenge itself.
> It documents the CTF-wide meta-track breadcrumb hidden inside this track.
> The meta-flag is scored by a separate, dedicated meta-track challenge entry.

---

## 🇫🇷 Français

### Concept

Un easter egg du **méta-track** (signé « C. GPT ») est caché dans cette épreuve.
Le principe : **la piste est dans Kafka, la charge utile est sur le serveur web.**

L'astuce repose sur une mauvaise direction : le dashboard annonce ouvertement le
broker Kafka et le Schema Registry, donc les joueurs se concentrent sur le broker
et ne pensent pas à fouiller le système de fichiers du serveur HTTP.

### Où c'est caché

1. **L'indice (Kafka).** Le topic `camp.broadcast` est le canal d'annonces commun
   à tout le camp. Tous ses messages ont `source: "camp-central"`, **sauf un** :

   ```json
   {"ts": ..., "source": "???",
    "msg": "Ils voient tout. They see everything. /assets/d6391ddfc7fb8be8e0962a3f48abc36e/2e4a57e510f005b14dae84721481540d/lore.txt"}
   ```

   On ne le trouve qu'en consommant `camp.broadcast` **depuis le début**
   (`--offset start`) avec les identifiants joueur (`player` / `camp2026`).
   C'est la « porte » : il faut déjà savoir se connecter au broker — la compétence
   enseignée par n'importe quelle épreuve du track.

2. **La charge utile (Web).** Le chemin pointe vers un fichier servi par le
   dashboard à une URL aléatoire (128 bits d'entropie par segment → dirbuster
   inutile). Il renvoie le contenu de [`lore.txt`](../src/dashboard/lore.txt), qui contient le
   récit + le méta-flag `DCI{???WH47N3X758073507220???}`.

### Comment le trouver (chemin prévu)

```bash
# 1) Consommer le canal commun avec les identifiants joueur
rpk topic consume camp.broadcast --offset start \
  -X user=player -X pass=camp2026 -X sasl.mechanism=SCRAM-SHA-256 \
  --brokers <host>:19092 | grep -i "voient tout"

# 2) Pivoter de Kafka (:19092) vers HTTP (:8080) et récupérer le fichier
curl http://<host>:8080/assets/d6391ddfc7fb8be8e0962a3f48abc36e/2e4a57e510f005b14dae84721481540d/lore.txt
```

### Détails d'implémentation

- L'indice est semé dans `src/seed/seed.py` → `seed_broadcast()`.
- Le fichier est servi par `src/dashboard/app.py` (constante `_LORE_TXT` + route
  exacte) ; le chemin n'est **référencé nulle part** dans le HTML du dashboard.
- N'affecte pas l'épreuve « Signal Brut » : le flag `FLAG_0` reste dans le champ
  `calibration_id` du topic `camp.iot.status`, intact.

---

## 🇬🇧 English

### Concept

A **meta-track** easter egg (signed "C. GPT") is hidden inside this challenge.
The idea: **the breadcrumb lives in Kafka, the payload lives on the web server.**

It relies on misdirection: the dashboard openly advertises the Kafka broker and
the Schema Registry, so players fixate on the broker and never think to probe the
HTTP server's filesystem.

### Where it's hidden

1. **The breadcrumb (Kafka).** Topic `camp.broadcast` is the camp-wide
   announcement channel. Every
   message carries `source: "camp-central"` **except one**:

   ```json
   {"ts": ..., "source": "???",
    "msg": "Ils voient tout. They see everything. /assets/d6391ddfc7fb8be8e0962a3f48abc36e/2e4a57e510f005b14dae84721481540d/lore.txt"}
   ```

   You only find it by consuming `camp.broadcast` **from the start**
   (`--offset start`) with the player credentials (`player` / `camp2026`).
   That's the gate: you must already know how to connect to the broker — the skill
   every challenge in this track teaches.

2. **The payload (Web).** The path points to a file served by the dashboard at a
   random URL (128 bits of entropy per segment → dirbuster impractical). It returns
   the contents of [`lore.txt`](../src/dashboard/lore.txt), which holds the lore + the meta-flag
   `DCI{???WH47N3X758073507220???}`.

### How to find it (intended path)

```bash
# 1) Consume the common channel with player credentials
rpk topic consume camp.broadcast --offset start \
  -X user=player -X pass=camp2026 -X sasl.mechanism=SCRAM-SHA-256 \
  --brokers <host>:19092 | grep -i "voient tout"

# 2) Pivot from Kafka (:19092) to HTTP (:8080) and fetch the file
curl http://<host>:8080/assets/d6391ddfc7fb8be8e0962a3f48abc36e/2e4a57e510f005b14dae84721481540d/lore.txt
```

### Implementation notes

- The breadcrumb is seeded in `src/seed/seed.py` → `seed_broadcast()`.
- The file is served by `src/dashboard/app.py` (constant `_LORE_TXT` + an exact
  route); the path is **referenced nowhere** in the dashboard HTML.
- Does not affect the "Signal Brut" challenge: `FLAG_0` remains in the
  `calibration_id` field of topic `camp.iot.status`, untouched.
