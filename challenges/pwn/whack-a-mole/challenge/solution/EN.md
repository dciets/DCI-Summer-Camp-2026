# Whack-A-Mole

## Prerequisites

Follow setup instructions [here](../../solve/README.md).

## Recon

1. Install the game: `adb install whack-a-mole.apk`
2. Try to win, quickly give up because the game requires super-human reflexes
3. Let's decompile the APK to see if we can find anything interesting: `jadx -d out whack-a-mole.apk`

Decompiling doesn't reveal any interesting application code like it would if it was a native Java / Kotlin application, so we must investigate further. We know it's a Unity APK (from the decompiled files as well as from the app splash screen). Look for typical Unity scripting backend: il2cpp. We find two relevant files:

- `./out/resources/assets/bin/Data/Managed/Metadata/global-metadata.dat`
- `./out/resources/lib/x86_64/libil2cpp.so`

Now that we know the APK was built with il2cpp, let's recover its types and
method names using cpp2il.

```bash
cpp2il --game-path whack-a-mole.apk \
       --output-as diffable-cs \
       --output-to dump/
```

The goal is to figure out a way to let our client automatically click the moles as soon as they come out. Here are the relevant pieces:

- `WhackClient/GameController._schedule`: schedules of all `MoleSpawn`
- `WhackClient/GameController.RegisterTap(cell)`: allows us to tap a given cell
- `WhackClient/GameController.CurrentTimeMs()`: use to know if a untapped cell is spawned or not
- `WhackClient/GameController.Update()`: We can hook this method for our bot logic
- `WhackEngine/MoleSpawn`: When a mole spawn, including its cell (SpawnMs)

Write `solve.js`:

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
    const count = schedule.method("get_Count").invoke(); // generic list methods
    const getItem = schedule.method("get_Item"); // generic list methods

    for (let i = 0; i < count; i++) {
      const mole = getItem.invoke(i); // MoleSpawn
      const index = mole.field("Index").value;
      if (tapped.has(index)) continue; // mole is already tapped

      const spawn = mole.field("SpawnMs").value;
      const cell = mole.field("Cell").value;

      // Tap as soon as the mole is up; one tap per mole.
      if (now >= spawn) {
          this.method("RegisterTap").invoke(cell);
          tapped.add(index);
      }
    }

    return ret;
  }
});
```

Compile solve.js:

```bash
npm init -y
npm i frida-il2cpp-bridge
npm i -D frida-compile
npx frida-compile solve.js -o _agent.js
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

Get the game package: `adb shell pm list packages | grep -i whack` -> `com.DefaultCompany.WhackAMole`

Run the aimbot against the challenge: `frida -U -f "com.DefaultCompany.WhackAMole" -l _agent.js` -> GET THE FLAG!

