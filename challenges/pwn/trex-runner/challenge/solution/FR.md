# Trex Runner

## Prérequis

Suivez les instructions d'installation [ici](../../solve/README.md).

## Reconnaissance

1. Installez le jeu : `adb install trex-runner.apk`
2. Essayez de gagner, puis abandonnez rapidement car le jeu exige des réflexes surhumains
3. Décompilons l'APK pour voir si on trouve quelque chose d'intéressant : `jadx -d out trex-runner.apk`

Le code source de l'application se trouve dans `./out/sources/com/ctf/trex`. Quelques extraits de code intéressants :

`public final class NativeBridge` est le pont avec le moteur de jeu. Et si on accrochait (hook) le score avec frida pour faire croire qu'on a gagné ?

```javascript
Java.perform(function () {
  var NativeBridge = Java.use("com.ctf.trex.NativeBridge");
  NativeBridge.score.implementation = function () {
    return 0x7fffffff;
  };
});
```

Malheureusement, ça ne fonctionne pas. Le serveur répond : `Server rejected the run`. Une analyse plus poussée en révèle la raison : `this.onEnd.invoke(Boolean.valueOf(didWin), CollectionsKt.toIntArray(this.jumpTicks));`. À la fin de la partie, le client envoie les ticks auxquels le trex a sauté. Cela suffit au serveur pour valider si on a réellement réussi une partie, ou si on a tenté de tricher.

Il y a donc une validation côté serveur pour s'assurer qu'on a joué loyalement. Il faut gagner la partie sans « tricher ». Et si on écrivait un programme qui saute à notre place ? Il suffit d'accrocher (hook) « GameController.shouldJump », ça devrait être assez simple !

Commençons par une approche naïve qui saute dès que le trex est au sol. Enregistrez ceci dans `solve.js` :

```javascript
Java.perform(function () {
  var GameController = Java.use("com.ctf.trex.GameController");
  var NativeBridge = Java.use("com.ctf.trex.NativeBridge");

  GameController.shouldJump.implementation = function () {
    var NB = NativeBridge.INSTANCE.value;
    if (NB === null) return false;
    if (!NB.onGround()) return false;

    return true;
  }
});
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

Essayons notre script : `frida -U -f com.ctf.trex -l solve.js`

À ce stade, vous devriez voir le jeu démarrer puis votre trex sauter frénétiquement jusqu'à sa mort inévitable. La bonne nouvelle, c'est qu'on a prouvé qu'on peut accrocher l'application et contrôler notre trex ; essayons maintenant de gagner ! La partie suivante demande un peu d'essais-erreurs, en jouant avec différentes valeurs et réglages. L'idée est qu'il est possible de connaître la position de chaque obstacle grâce à `NativeBridge.obstacleCount()` et `NativeBrdige.obstacleX()`, donc on peut essayer de sauter lorsque l'obstacle le plus proche est à une certaine distance de notre trex.

1. Déterminez la position du trex et des obstacles. Dans `GameView.java`, on trouve :

```java
float dinoLeft = scale * 100.0f;
// ...
canvas.drawRect(dinoLeft, dinoTop, dinoLeft + (44.0f * scale), dinoBottom, this.paint);
```

Donc le côté gauche du trex est à X = 100, et son côté droit à X = 144 (on peut ignorer scale).

Si on lit simplement `obstacleX()`, on remarque que les valeurs sont beaucoup trop élevées. C'est parce que toutes les coordonnées en pixels sont divisées par 256 avant d'être affichées :

```java
float sx = this.snapshot[(i * 3) + 8] / 256.0f;
```

2. Mettez à jour `solve.js` pour faire sauter le trex lorsqu'il est à une distance fixe de l'obstacle le plus proche :

```javascript
Java.perform(function () {
  let FP = 256.0 // extrait de GameView.java
  let TREX_POS = 100+44; // extrait de GameView.java
  let JUMP_CUTOFF = 112.56; // essais-erreurs

  var GameController = Java.use("com.ctf.trex.GameController");
  var NativeBridge = Java.use("com.ctf.trex.NativeBridge");
  
  GameController.shouldJump.implementation = function () {
    var NB = NativeBridge.INSTANCE.value;
    if (NB === null) return false;
    if (!NB.onGround()) return false;

    var nearestX = 99999999;
    for (var i = 0; i < NB.obstacleCount(); i++) {
      var x = NB.obstacleX(i) / FP;
      if (x > TREX_POS && x < nearestX) {
        nearestX = x;
      }
    }

    if (nearestX-TREX_POS < JUMP_CUTOFF) {
      return true;
    }

    return false;
  }
});
```

C'est bien mieux, mais le trex finit quand même par mourir. La raison est simple : le jeu accélère à mesure qu'il progresse. Vous pouvez voir la vitesse augmenter en affichant `console.log("SPEED: " + NB.speed());`. La correction est simple : utilisez vitesse actuelle / vitesse de base pour calculer le multiplicateur de JUMP_CUTOFF. Le résultat final est :


```javascript
Java.perform(function () {
  let FP = 256.0 // extrait de GameView.java
  let TREX_POS = 100+44; // extrait de GameView.java
  let JUMP_CUTOFF = 112.56; // essais-erreurs
  let BASE_SPEED = 3000.0; // extrait à l'exécution

  var GameController = Java.use("com.ctf.trex.GameController");
  var NativeBridge = Java.use("com.ctf.trex.NativeBridge");
  
  GameController.shouldJump.implementation = function () {
    var NB = NativeBridge.INSTANCE.value;
    if (NB === null) return false;
    if (!NB.onGround()) return false;

    var nearestX = 99999999;
    for (var i = 0; i < NB.obstacleCount(); i++) {
      var x = NB.obstacleX(i) / FP;
      if (x > TREX_POS && x < nearestX) {
        nearestX = x;
      }
    }

    var speedRatio = NB.speed() / BASE_SPEED;
    if (nearestX-TREX_POS < JUMP_CUTOFF * speedRatio) {
      return true;
    }

    return false;
  }
});
```

Un dernier `frida -U -f com.ctf.trex -l solve.js` et vous obtenez le flag !
