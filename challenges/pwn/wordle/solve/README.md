# Wordle Writeups

Writeups for the Wordle challenges. The "toolbox" container uses hardware acceleration that is only available on Linux and assumes you are using X11. For other setups, you will have to install the dependencies manually.

## Table of Contents

- [Setup](#setup)
  - [Linux with X11](#linux-with-x11) (recommended)
  - [Other platforms](#other-platforms)
- [Solve](#solve)
  - [Level 1](#level-1)
  - [Level 2](#level-2)
  - [Level 3](#level-3)

## Setup

### Linux with X11 (recommended)

One-time setup for the solve toolbox:

```bash
# build solve toolbox
docker build -t nanogames-toolbox .
# copy apk in solve workspace
cp ../wordle.apk workspace
# allow docker to connect to X server
xhost +local:docker
```

Run the toolbox container:

```bash
# start solve toolbox
docker run --rm -it \
    --network host \
    --dns=8.8.8.8 \
    --device /dev/kvm \
    -e DISPLAY=$DISPLAY \
    -v /tmp/.X11-unix:/tmp/.X11-unix \
    -v "$(pwd)/workspace":/workspace \
    nanogames-toolbox

# setup emulator (inside the container)
sdkmanager "system-images;android-34;google_apis;x86_64"
echo "no" | avdmanager create avd -n ctf -k "system-images;android-34;google_apis;x86_64"
emulator -avd ctf -no-window -gpu swiftshader_indirect -writable-system > emu.log 2>&1 &
adb wait-for-device
scrcpy --no-audio > scrcpy.log 2>&1 &
```

### Other platforms

- [Android Studio/Android Sdk](https://developer.android.com/studio) is installed
- An Android Virtual Device (AVD) was created. Setup documentation available [here](https://developer.android.com/studio/run/managing-avds)
    - This writeup assume you are using the `system-images;android-34;google_apis;x86_64` image
- Emulator and adb executables from Android Sdk have been added to $PATH variable
    - emulator usually located at /home/<YourUser>/Android/Sdk/emulator/emulator on Linux systems
    - adb usually located at /home/<YourUser>/Android/Sdk/platform-tools/adb on Linux systems
- mitmproxy: [install here](https://www.mitmproxy.org/), and run once to generate its CA certificate
    - Windows usual location: `C:\Users\<YourUser>\.mitmproxy\`
    - macOS / Linux usual location: `~/.mitmproxy/`
- objection: [see github](https://github.com/sensepost/objection)
- frida: [see github](https://github.com/frida/frida)

Boot the emulator with `-writable-system`

## Solve

### Level 1

- FR: [solution en français](../challenges/level1/solution/FR.md)
- EN: [english solution](../challenges/level1/solution/EN.md)

### Level 2

- FR: [solution en français](../challenges/level2/solution/FR.md)
- EN: [english solution](../challenges/level2/solution/EN.md)

### Level 3

- FR: [solution en français](../challenges/level3/solution/FR.md)
- EN: [english solution](../challenges/level3/solution/EN.md)
