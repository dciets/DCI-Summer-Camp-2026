# Wordle (Méta)

## Prérequis

Suivez les instructions d'installation [ici](../../../solve/README.md). Vous devez aussi
pouvoir intercepter le trafic de l'application (voir la solution du Niveau 1 pour la
configuration de mitmproxy).

## Reconnaissance

1. Interceptez `GET /api/wordle/<niveau>/word`. En plus des habituels `word` et `token`,
   la réponse contient un champ supplémentaire :
   ```json
   { "word": "WARMTH", "token": "...", "hiddenWord": "??????" }
   ```
2. `hiddenWord` n'apparaît jamais dans l'interface — on ne le voit que sur le réseau.
   Dans le jeu, les tuiles `?` tombent comme n'importe quelle autre lettre : ce mot caché
   est donc réellement jouable.

## Solution

1. Jouez le niveau, mais au lieu d'attraper le vrai mot, attrapez six tuiles `?` pour
   épeler `??????`. Le jeu l'accepte comme une victoire et envoie
   `{ "word": "??????", "token": ... }` à `/validate`.
2. Au lieu d'un flag, le serveur renvoie un message dessiné et obfusqué. Il s'affiche
   dans la fenêtre de victoire (même canal chiffré de canvas-ops que pour un flag) et on
   y lit :
   ```
   GET HIDD3N_36336232.TXT
   ```
3. Cela pointe vers un fichier caché. Récupérez-le :
   ```bash
   curl http://<hôte>/HIDD3N_36336232.TXT
   ```
   La première ligne est le flag ; le reste est le message laissé pour la méta-piste.

Flag: `DCI{???4PKH4CK3R23400273???}`
