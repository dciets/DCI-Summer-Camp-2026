# Wordle (Niveau 3)

## Prérequis

Suivez les instructions d'installation [ici](../../../solve/README.md).

## Reconnaissance

1. Avec la même configuration qu'au niveau 2 (mitmproxy en cours d'exécution, certificat approuvé), démarrez le niveau 3
2. Remarquez : « SSL pinning failed »

Le niveau 3 impose le HTTPS avec épinglage de certificat (SSL pinning), il rejette donc notre certificat mitmproxy même s'il est approuvé par l'appareil.

## Solution

1. Déployez et démarrez frida-server sur l'appareil (objection pilote l'application via Frida). La version doit correspondre à celle de `frida` sur l'hôte, déduisez-la donc avec `frida --version` :

```bash
VER=$(frida --version)
ABI=$(adb shell getprop ro.product.cpu.abi)
wget https://github.com/frida/frida/releases/download/$VER/frida-server-$VER-android-$ABI.xz
unxz frida-server-$VER-android-$ABI.xz

adb root
adb push frida-server-$VER-android-$ABI /data/local/tmp/frida-server
adb shell chmod 755 /data/local/tmp/frida-server
adb shell /data/local/tmp/frida-server &
```

2. Lancez l'application si elle n'est pas déjà en cours d'exécution

```bash
adb shell monkey -p com.jfgauron.wordlegame -c android.intent.category.LAUNCHER 1
```

3. Attachez objection et désactivez l'épinglage :

```bash
objection -n com.jfgauron.wordlegame start --startup-command "android sslpinning disable"
```

Relancez le niveau 3, cherchez le mot secret dans `mitm.log` : gagnez la partie !
