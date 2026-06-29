# Whack-A-Mole Writeup

Writeup for the Whack-A-Mole challenges. The "toolbox" container uses hardware acceleration that is only available on Linux and assumes you are using X11. For other setups, you will have to install the dependencies manually.

## Table of Contents

- [Setup](#setup)
  - [Linux with X11](#linux-with-x11) (recommended)
  - [Other platforms](#other-platforms)
- [Solve](#solve)

## Setup

### Linux with X11 (recommended)

One-time setup for the solve toolbox:

```bash
# build solve toolbox
docker build -t nanogames-toolbox .
# copy apk in solve workspace
cp ../whack-a-mole.apk workspace
# allow docker to connect to X server
xhost +local:docker
```

Run the toolbox container:

```bash
# start the toolbox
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
scrcpy --no-audio > scrcpy.log 2>&1 & # sometimes you need to run it again while the phone boots
```

### Other platforms

- [Android Studio/Android Sdk](https://developer.android.com/studio) is installed
- An Android Virtual Device (AVD) was created. Setup documentation available [here](https://developer.android.com/studio/run/managing-avds)
    - This writeup assume you are using the `system-images;android-34;google_apis;x86_64` image
- Emulator and adb executables from Android Sdk have been added to $PATH variable
    - emulator usually located at /home/<YourUser>/Android/Sdk/emulator/emulator on Linux systems
    - adb usually located at /home/<YourUser>/Android/Sdk/platform-tools/adb on Linux systems
- frida: [see github](https://github.com/frida/frida)
- Cpp2IL: [see github](https://github.com/SamboyCoding/Cpp2IL)

Boot the emulator with `-writable-system`

## Solve

- FR: [solution en français](../challenge/solution/FR.md)
- EN: [english solution](../challenge/solution/EN.md)
