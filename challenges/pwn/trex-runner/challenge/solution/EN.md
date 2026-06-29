# Trex Runner

## Prerequisites

Follow setup instructions [here](../../solve/README.md).

## Recon

1. Install the game: `adb install trex-runner.apk`
2. Try to win, quickly give up because the game requires super-human reflexes
3. Let's decompile the APK to see if we can find anything interesting: `jadx -d out trex-runner.apk`

The application source code can be found in `./out/sources/com/ctf/trex`. A few interesting code snippet:

`public final class NativeBridge` is the bridge with the game engine. What if we hooked the score using frida to say we won the game?

```javascript
Java.perform(function () {
  var NativeBridge = Java.use("com.ctf.trex.NativeBridge");
  NativeBridge.score.implementation = function () {
    return 0x7fffffff;
  };
});
```

Sadly, this does not work. The server returns: `Server rejected the run`. Further analysis reveals the reason: `this.onEnd.invoke(Boolean.valueOf(didWin), CollectionsKt.toIntArray(this.jumpTicks));`. After the game ends, the client sends the ticks at which the trex jumped. This is enough for the server to validate whether we had real successful run, or if we tried to cheat.

So there is some server-side validation to ensure we played fairly. We need to win the game without "cheating". What if we wrote a program to jump for us? We simply need to hook "GameController.shouldJump", that should be easy enough!

Start with a naive approach which jumps whenever the trex is on the ground. Save this to `solve.js`:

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

Next, we need to start frida-server on the device:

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

Try our script: `frida -U -f com.ctf.trex -l solve.js`

At this point you should see the game starting and then your trex frantically jumping until its unavoidable demise. The good news is we proved we can hook the application and control our trex, let's try to win now! The next part requires a bit of trial and error, playing with different values and settings. The idea is that it is possible to know where every obstacles are using `NativeBridge.obstacleCount()` and `NativeBrdige.obstacleX()`, so we can try and jump when the nearest obstacle is at a certain distance from our trex.

1. Find out the trex and obstacle positions. In `GameView.java`, we find:

```java
float dinoLeft = scale * 100.0f;
// ...
canvas.drawRect(dinoLeft, dinoTop, dinoLeft + (44.0f * scale), dinoBottom, this.paint);
```

So the left side of the trex is at X = 100, and right side of the trex is at X = 144 (we can ignore scale).

If we simply read `obstacleX()`, we will notice the values are way too high. This is because all pixel coordinates are divided by 256 before being displayed:

```java
float sx = this.snapshot[(i * 3) + 8] / 256.0f;
```

2. Update `solve.js` to make the trex jump when is at a fixed distance from the nearest obstacle:

```javascript
Java.perform(function () {
  let FP = 256.0 // extracted from GameView.java
  let TREX_POS = 100+44; // extracted from GameView.java
  let JUMP_CUTOFF = 112.56; // Trial and error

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

This is much better, but the trex still ends up dying. The reason is simple: The game accelerates as it progress. You can see the speed increasing by logging `console.log("SPEED: " + NB.speed());`. This is a simple fix: Use current speed / base speed to calculate the multiplier for JUMP_CUTOFF. The end result is:


```javascript
Java.perform(function () {
  let FP = 256.0 // extracted from GameView.java
  let TREX_POS = 100+44; // extracted from GameView.java
  let JUMP_CUTOFF = 112.56; // Trial and error
  let BASE_SPEED = 3000.0; // extracted at runtime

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

One final `frida -U -f com.ctf.trex -l solve.js` and you get the flag!
