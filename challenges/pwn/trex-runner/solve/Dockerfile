# =============================================================================
# Nanogames — unified SOLVE toolbox
#
# One image with every dependency needed to solve all three challenges:
#
#   wordle        — mitmproxy + frida + objection
#   trex-runner   — Frida runtime hooking + jadx static analysis
#   whack-a-mole  — Frida + frida-il2cpp-bridge (frida-compile) + Cpp2IL
#                   (IL2CPP symbol recovery)
#
# =============================================================================
FROM debian:bookworm-slim

# ---- Pinned versions -------------------------------------------------------
ARG FRIDA_VERSION=17.11.0
ARG JADX_VERSION=1.5.0
ARG CPP2IL_VERSION=2022.1.0-pre-release.21
ARG APKTOOL_VERSION=2.9.3
ARG ANDROID_BUILD_TOOLS=34.0.0
ARG NODE_MAJOR=20
ARG SCRCPY_VERSION=4.0

ENV DEBIAN_FRONTEND=noninteractive \
    JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64 \
    JADX_HOME=/opt/jadx \
    ANDROID_SDK_ROOT=/opt/android-sdk

# ---- Base OS packages ------------------------------------------------------
# The lib* packages are the shared libraries the Android `emulator` binary links
# against. The `emulator` engine itself is installed below via sdkmanager; the
# user only supplies a system image + AVD of their choice, e.g.:
#   sdkmanager "system-images;android-34;google_apis;x86_64"
#   avdmanager create avd -n ctf -k "system-images;android-34;google_apis;x86_64"
#   emulator -avd ctf            # needs `docker run --device /dev/kvm`
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates curl wget gnupg git \
        unzip xz-utils zip \
        jq openssl \
        openjdk-17-jdk-headless \
        python3 python3-pip python3-venv python-is-python3 \
        usbutils file patchelf \
        libudev1 libxkbcommon0 \
        libc6 libstdc++6 libgl1 libglu1-mesa \
        libx11-6 libxcb1 libxext6 libxfixes3 libxdamage1 libxcomposite1 \
        libxcursor1 libxi6 libxtst6 libxrandr2 libxrender1 \
        libnss3 libasound2 libpulse0 libdbus-1-3 && \
    rm -rf /var/lib/apt/lists/*

# ---- Node.js (NodeSource) — for frida-compile / frida-il2cpp-bridge --------
RUN curl -fsSL https://deb.nodesource.com/setup_${NODE_MAJOR}.x | bash - && \
    apt-get install -y --no-install-recommends nodejs && \
    rm -rf /var/lib/apt/lists/*

# ---- Frida tooling ---------------------------------------------------------
# frida (core CLI: frida, frida-ps, frida-trace) pinned to match frida-server.
# mitmproxy for inspecting the (HTTP/TLS) challenge traffic (wordle proxy path).
# objection for the off-the-shelf SSL-pinning bypass / APK patching used in the
# wordle level-3 walkthrough (`objection sslpinning disable`, `objection patchapk`).
RUN pip3 install --no-cache-dir --break-system-packages \
        "frida==${FRIDA_VERSION}" "frida-tools" mitmproxy objection

# frida-compile + frida-il2cpp-bridge: the whack-a-mole agent imports the
# bridge and is bundled into a single _agent.js with frida-compile. Pre-install
# both in a scratch project so `npx frida-compile` resolves the bridge offline.
RUN mkdir -p /opt/whack-agent && cd /opt/whack-agent && \
    npm init -y >/dev/null 2>&1 && \
    npm install frida-il2cpp-bridge >/dev/null 2>&1 && \
    npm install -D frida-compile >/dev/null 2>&1 && \
    npm install -g frida-compile >/dev/null 2>&1
ENV NODE_PATH=/opt/whack-agent/node_modules

# ---- Android SDK: platform-tools (adb) + build-tools (apksigner, zipalign) -
# build-tools are needed to re-sign a repackaged APK and by `objection patchapk`
# (wordle: strip pinning / inject frida-gadget when the device can't be rooted).
RUN mkdir -p ${ANDROID_SDK_ROOT}/cmdline-tools && \
    wget -q https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip \
        -O /tmp/cmdtools.zip && \
    unzip -q /tmp/cmdtools.zip -d ${ANDROID_SDK_ROOT}/cmdline-tools && \
    mv ${ANDROID_SDK_ROOT}/cmdline-tools/cmdline-tools ${ANDROID_SDK_ROOT}/cmdline-tools/latest && \
    rm /tmp/cmdtools.zip && \
    yes | ${ANDROID_SDK_ROOT}/cmdline-tools/latest/bin/sdkmanager --licenses >/dev/null && \
    ${ANDROID_SDK_ROOT}/cmdline-tools/latest/bin/sdkmanager \
        "platform-tools" \
        "build-tools;${ANDROID_BUILD_TOOLS}" \
        "emulator" >/dev/null

# ---- apktool (disassemble/repackage APKs — wordle repackage path) ----------
RUN wget -q "https://github.com/iBotPeaches/Apktool/releases/download/v${APKTOOL_VERSION}/apktool_${APKTOOL_VERSION}.jar" \
        -O /opt/apktool.jar && \
    printf '#!/bin/sh\nexec java -jar /opt/apktool.jar "$@"\n' > /usr/local/bin/apktool && \
    chmod +x /usr/local/bin/apktool

# ---- scrcpy (mirror/control the device — not in bookworm apt) --------------
# Upstream prebuilt Linux x86_64 build; SDL2 + ffmpeg are statically linked, so
# it only needs libudev/libxkbcommon (above) plus the X11 stack at runtime.
# Needs X11 forwarding to show its window (see README).
RUN wget -q "https://github.com/Genymobile/scrcpy/releases/download/v${SCRCPY_VERSION}/scrcpy-linux-x86_64-v${SCRCPY_VERSION}.tar.gz" \
        -O /tmp/scrcpy.tar.gz && \
    mkdir -p /opt/scrcpy && \
    tar -xzf /tmp/scrcpy.tar.gz -C /opt/scrcpy --strip-components=1 && \
    rm /tmp/scrcpy.tar.gz && \
    ln -s /opt/scrcpy/scrcpy /usr/local/bin/scrcpy && \
    rm -f /opt/scrcpy/adb
ENV SCRCPY_SERVER_PATH=/opt/scrcpy/scrcpy-server \
    ADB=${ANDROID_SDK_ROOT}/platform-tools/adb

# ---- jadx (APK decompiler — trex static analysis) --------------------------
RUN wget -q "https://github.com/skylot/jadx/releases/download/v${JADX_VERSION}/jadx-${JADX_VERSION}.zip" \
        -O /tmp/jadx.zip && \
    unzip -q /tmp/jadx.zip -d ${JADX_HOME} && rm /tmp/jadx.zip

# ---- Cpp2IL (IL2CPP symbol recovery — whack-a-mole) ------------------------
# Recovers class/method names from libil2cpp.so + global-metadata.dat. Actively
# maintained and ships a self-contained native Linux binary (no .NET runtime),
# and it parses every Unity metadata version we care about. Used as `cpp2il`.
RUN wget -q "https://github.com/SamboyCoding/Cpp2IL/releases/download/${CPP2IL_VERSION}/Cpp2IL-${CPP2IL_VERSION}-Linux" \
        -O /usr/local/bin/cpp2il && chmod +x /usr/local/bin/cpp2il

ENV PATH=${PATH}:${ANDROID_SDK_ROOT}/platform-tools:${ANDROID_SDK_ROOT}/build-tools/${ANDROID_BUILD_TOOLS}:${ANDROID_SDK_ROOT}/cmdline-tools/latest/bin:${ANDROID_SDK_ROOT}/emulator:${JADX_HOME}/bin

WORKDIR /workspace
CMD ["/bin/bash"]
