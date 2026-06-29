# Whack-A-Mole

## Prérequis

Suivez les instructions d'installation [ici](../../solve/README.md).

## Reconnaissance

1. Installez le jeu : `adb install whack-a-mole.apk`
2. Essayez de gagner, puis abandonnez rapidement parce que le jeu exige des réflexes surhumains
3. Décompilons l'APK pour voir si on trouve quelque chose d'intéressant : `jadx -d out whack-a-mole.apk`

La décompilation ne révèle aucun code applicatif intéressant comme ce serait le cas pour une application Java / Kotlin native, il faut donc creuser davantage. On sait que c'est un APK Unity (d'après les fichiers décompilés ainsi que l'écran de démarrage de l'application). On cherche le backend de script typique de Unity : il2cpp. On trouve deux fichiers pertinents :

- `./out/resources/assets/bin/Data/Managed/Metadata/global-metadata.dat`
- `./out/resources/lib/x86_64/libil2cpp.so`

Maintenant qu'on sait que l'APK a été construit avec il2cpp, récupérons ses types et noms de méthodes à l'aide de cpp2il.

```bash
cpp2il --game-path whack-a-mole.apk \
       --output-as diffable-cs \
       --output-to dump/
```

L'objectif est de trouver un moyen de laisser notre client cliquer automatiquement sur les taupes dès qu'elles sortent. Voici les éléments pertinents :

- `WhackClient/GameController._schedule` : les calendriers de tous les `MoleSpawn`
- `WhackClient/GameController.RegisterTap(cell)` : nous permet de taper une cellule donnée
- `WhackClient/GameController.CurrentTimeMs()` : sert à savoir si une cellule non tapée est sortie ou non
- `WhackClient/GameController.Update()` : on peut hooker cette méthode pour la logique de notre bot
- `WhackEngine/MoleSpawn` : la sortie d'une taupe, y compris sa cellule (SpawnMs)

Écrivez `solve.js` :

```javascript
import "frida-il2cpp-bridge";

Il2Cpp.perform(() => {
  Il2Cpp.$config.unityVersion = "2022.3.62f1";

  const game = Il2Cpp.domain.assembly("WhackClient").image;
  const GameController = game.class("WhackClient.GameController");
  const tapped = new Set();

  GameController.method("Update").implementation = function () {
    const ret = this.method("Update").invoke();

    const now = this.method("CurrentTimeMs").invoke();
    const schedule = this.field("_schedule").value;  // List<MoleSpawn>
    const count = schedule.method("get_Count").invoke(); // méthodes génériques de liste
    const getItem = schedule.method("get_Item"); // méthodes génériques de liste

    for (let i = 0; i < count; i++) {
      const mole = getItem.invoke(i); // MoleSpawn
      const index = mole.field("Index").value;
      if (tapped.has(index)) continue; // la taupe est déjà tapée

      const spawn = mole.field("SpawnMs").value;
      const cell = mole.field("Cell").value;

      // Taper dès que la taupe est sortie ; un seul tap par taupe.
      if (now >= spawn) {
          this.method("RegisterTap").invoke(cell);
          tapped.add(index);
      }
    }

    return ret;
  }
});
```

Compilez solve.js :

```bash
npm init -y
npm i frida-il2cpp-bridge
npm i -D frida-compile
npx frida-compile solve.js -o _agent.js
```

Ensuite, il faut démarrer frida-server sur l'appareil :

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

Récupérez le package du jeu : `adb shell pm list packages | grep -i whack` -> `com.DefaultCompany.WhackAMole`

Lancez l'aimbot contre le défi : `frida -U -f "com.DefaultCompany.WhackAMole" -l _agent.js` -> RÉCUPÉREZ LE FLAG !
