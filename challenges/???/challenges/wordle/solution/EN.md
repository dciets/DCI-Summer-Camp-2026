# Wordle (Meta)

## Prerequisites

Follow setup instructions [here](../../../solve/README.md). You also need to be able to
intercept the app's traffic (see the Level 1 solution for the mitmproxy setup).

## Recon

1. Intercept `GET /api/wordle/<level>/word`. Besides the usual `word` and `token`, the
   response carries an extra field:
   ```json
   { "word": "WARMTH", "token": "...", "hiddenWord": "??????" }
   ```
2. `hiddenWord` never appears in the UI — it only shows up on the wire. In the game,
   `?` tiles fall just like any other letter, so that hidden word is actually playable.

## Solve

1. Play the level, but instead of catching the real word, catch six `?` tiles to spell
   `??????`. The game accepts it as a win and submits
   `{ "word": "??????", "token": ... }` to `/validate`.
2. Instead of a flag, the server returns an obfuscated drawn message. It renders in the
   win modal (same encrypted canvas-ops channel as a flag) and reads:
   ```
   GET HIDD3N_36336232.TXT
   ```
3. That points at a hidden file. Fetch it:
   ```bash
   curl http://<host>/HIDD3N_36336232.TXT
   ```
   The first line is the flag; the rest is the message left behind for the meta-track.

Flag: `DCI{???4PKH4CK3R23400273???}`
