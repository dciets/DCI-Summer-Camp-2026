# Wordle (Level 1)

## Prerequisites

Follow setup instructions [here](../../../solve/README.md).

## Recon

1. Install the game: `adb install wordle.apk`
2. Start the game and run "Level 1": Notice the "Fetching secret word..."

What if we tried to intercept the secret word? Let's try it out!

## Solve

1. Proxy traffic to mitmproxy: `adb shell settings put global http_proxy 10.0.2.2:8080` (10.0.2.2 is the host machine alias)
2. Start mitmproxy: `mitmdump -p 8080 --flow-detail 3 > mitm.log 2>&1 &`
3. Restart the level 1, check `mitm.log` for the secret word: win the game!
