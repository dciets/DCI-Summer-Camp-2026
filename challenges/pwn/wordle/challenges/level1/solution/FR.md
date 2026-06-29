# Wordle (Niveau 1)

## Prérequis

Suivez les instructions d'installation [ici](../../../solve/README.md).

## Reconnaissance

1. Installez le jeu : `adb install wordle.apk`
2. Démarrez le jeu et lancez « Level 1 » : remarquez le « Fetching secret word... »

Et si on essayait d'intercepter le mot secret ?

## Solution

1. Redirigez le trafic vers mitmproxy : `adb shell settings put global http_proxy 10.0.2.2:8080` (10.0.2.2 est l'alias de la machine hôte)
2. Démarrez mitmproxy : `mitmdump -p 8080 --flow-detail 3 > mitm.log 2>&1 &`
3. Relancez le niveau 1, cherchez le mot secret dans `mitm.log` : gagnez la partie !
