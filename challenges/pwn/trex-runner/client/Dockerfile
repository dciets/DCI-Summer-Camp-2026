# Builder image for the trex-runner Android client. It contains only the
# toolchain (JDK 17 + Android SDK/NDK/CMake); the challenge source is bind-mounted
# at /workspace at run time, so the same image rebuilds any revision:
#
#   docker build -t trex-runner-builder -f client/Dockerfile client
#   docker run --rm --user $(id -u):$(id -g) -v "$(pwd)":/workspace trex-runner-builder
#
# Produces /workspace/output/trex-runner.apk with the server URL from
# client/.env baked in (see client/.env.example).
FROM eclipse-temurin:17-jdk-jammy

# Pinned to match android/ (gradle wrapper 8.9, AGP 8.5.2, cmake 3.22.1).
ENV ANDROID_SDK_ROOT=/opt/android-sdk \
    ANDROID_HOME=/opt/android-sdk \
    ANDROID_PLATFORM=android-34 \
    ANDROID_BUILD_TOOLS=34.0.0 \
    ANDROID_NDK=26.1.10909125 \
    ANDROID_CMAKE=3.22.1 \
    DEBIAN_FRONTEND=noninteractive \
    GRADLE_USER_HOME=/tmp/.gradle \
    HOME=/tmp

RUN apt-get update && apt-get install -y --no-install-recommends \
        unzip wget ca-certificates && \
    rm -rf /var/lib/apt/lists/*

# Android cmdline-tools + the SDK components the build needs. We pre-install
# everything so the build never has to write into the (root-owned) SDK at run
# time — the container runs as an arbitrary host uid.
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
    chmod -R a+rX ${ANDROID_SDK_ROOT}

ENV PATH=${PATH}:${ANDROID_SDK_ROOT}/cmdline-tools/latest/bin:${ANDROID_SDK_ROOT}/platform-tools:${ANDROID_SDK_ROOT}/build-tools/${ANDROID_BUILD_TOOLS}

COPY build-apk.sh /usr/local/bin/build-apk.sh
RUN chmod +x /usr/local/bin/build-apk.sh

WORKDIR /workspace
ENTRYPOINT ["/usr/local/bin/build-apk.sh"]
