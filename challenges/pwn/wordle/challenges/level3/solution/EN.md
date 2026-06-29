# Wordle (Level 3)

## Prerequisites

Follow setup instructions [here](../../../solve/README.md).

## Recon

1. With the same setup as level 2 (mitmproxy running, trusted certificate), start level 3
2. Notice: "SSL pinning failed"

Level 3 enforces HTTPS with SSL pinning, so it rejects our mitmproxy certificate even if it is trusted by the device.

## Solve

1. Push and start frida-server on the device (objection drives the app through Frida). The version must match the host `frida`, so derive it with `frida --version`:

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

2. Launch the app if it is not already running

```bash
adb shell monkey -p com.jfgauron.wordlegame -c android.intent.category.LAUNCHER 1
```

3. Attach objection and disable pinning:

```bash
objection -n com.jfgauron.wordlegame start --startup-command "android sslpinning disable"
```

Restart level 3, check `mitm.log` for the secret word: win the game!
