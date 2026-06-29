# Builder image for the wordle Expo/React Native client. Contains only the
# toolchain (Node 20 + JDK 17 + Android SDK/NDK/CMake); the challenge source is
# bind-mounted at /workspace at run time:
#
#   docker build -t wordle-builder -f client/Dockerfile client
#   docker run --rm --user $(id -u):$(id -g) -v "$(pwd)":/workspace wordle-builder
#
# Produces /workspace/output/wordle.apk with the server URL + SSL pin hashes
# from client/.env baked in (see client/.env.example).
FROM eclipse-temurin:17-jdk-jammy

# Pinned to match Expo SDK 52 / React Native 0.76 (compileSdk 35, NDK 26.1.x —
# this is the ndkVersion the generated android/ project requests).
ENV ANDROID_SDK_ROOT=/opt/android-sdk \
    ANDROID_HOME=/opt/android-sdk \
    ANDROID_PLATFORM=android-35 \
    ANDROID_BUILD_TOOLS=35.0.0 \
    ANDROID_NDK=26.1.10909125 \
    ANDROID_CMAKE=3.22.1 \
    DEBIAN_FRONTEND=noninteractive \
    GRADLE_USER_HOME=/tmp/.gradle \
    ANDROID_USER_HOME=/tmp/.android \
    HOME=/tmp

# Node 20 (for npm/expo/Metro) + unpack tooling.
RUN apt-get update && apt-get install -y --no-install-recommends \
        curl unzip wget git ca-certificates python3 openssl && \
    curl -fsSL https://deb.nodesource.com/setup_20.x | bash - && \
    apt-get install -y --no-install-recommends nodejs && \
    rm -rf /var/lib/apt/lists/*

# Android cmdline-tools + SDK components. Pre-installed so the build never has to
# write into the (root-owned) SDK at run time — the container runs as an
# arbitrary host uid.
RUN mkdir -p ${ANDROID_SDK_ROOT}/cmdline-tools && \
    wget -q https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip -O /tmp/cmdtools.zip && \
    unzip -q /tmp/cmdtools.zip -d ${ANDROID_SDK_ROOT}/cmdline-tools && \
    mv ${ANDROID_SDK_ROOT}/cmdline-tools/cmdline-tools ${ANDROID_SDK_ROOT}/cmdline-tools/latest && \
    rm /tmp/cmdtools.zip && \
    yes | ${ANDROID_SDK_ROOT}/cmdline-tools/latest/bin/sdkmanager --licenses >/dev/null && \
    ${ANDROID_SDK_ROOT}/cmdline-tools/latest/bin/sdkmanager \
        "platform-tools" \
        "platforms;${ANDROID_PLATFORM}" \
        "build-tools;${ANDROID_BUILD_TOOLS}" \
        "ndk;${ANDROID_NDK}" \
        "cmake;${ANDROID_CMAKE}" >/dev/null && \
    # World-writable so an arbitrary --user uid can still let Gradle/AGP write
    # (license acks, or auto-installing a component the RN project pins) — the
    # SDK dir is otherwise root-owned and the build runs as the host uid.
    chmod -R a+rwX ${ANDROID_SDK_ROOT}

ENV PATH=${PATH}:${ANDROID_SDK_ROOT}/cmdline-tools/latest/bin:${ANDROID_SDK_ROOT}/platform-tools:${ANDROID_SDK_ROOT}/build-tools/${ANDROID_BUILD_TOOLS}

COPY build-apk.sh /usr/local/bin/build-apk.sh
RUN chmod +x /usr/local/bin/build-apk.sh

WORKDIR /workspace
ENTRYPOINT ["/usr/local/bin/build-apk.sh"]
