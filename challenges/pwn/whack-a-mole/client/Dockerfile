ARG UNITY_IMAGE=unityci/editor:ubuntu-2022.3.62f1-android-3.2.2
FROM ${UNITY_IMAGE}

# The run command uses --user $(id -u) (so the APK is owned by the host user);
# point HOME at a writable dir so Unity's caches + license land somewhere an
# arbitrary uid can write. That uid has no /etc/passwd entry, so the JVM can't
# resolve a home from the passwd db and user.home becomes the literal "?".
# Gradle then looks for the Android debug keystore at "?/.android/debug.keystore"
# and :launcher:packageRelease fails. JAVA_TOOL_OPTIONS pins user.home=/tmp for
# every JVM (Gradle, sdkmanager) so that path resolves to /tmp/.android.
ENV HOME=/tmp \
    JAVA_TOOL_OPTIONS=-Duser.home=/tmp

# Pre-create Unity's cache/config/state dirs world-writable. The base image's
# /tmp/.cache is root-owned, so an arbitrary --user uid can't create
# /tmp/.cache/unity3d at runtime ("CreateDirectory ... failed"). Opening these
# up lets any uid write them.
RUN mkdir -p /tmp/.cache/unity3d /tmp/.config/unity3d /tmp/.local/share/unity3d \
 && chmod -R 0777 /tmp/.cache /tmp/.config /tmp/.local

# Pre-create the standard Android debug keystore at user.home/.android (Unity
# signs the release APK with it when no custom keystore is set). Uses the
# well-known debug credentials so AGP accepts it. World-writable so any --user
# uid can read it.
# keytool isn't on PATH in the GameCI image (the JDK ships with the Android
# module under /opt/unity), so locate it rather than assume PATH.
RUN set -eu; \
    KEYTOOL="$(find /opt /usr -name keytool -type f 2>/dev/null | head -n1)"; \
    [ -n "$KEYTOOL" ] || KEYTOOL="$(find / -name keytool -type f 2>/dev/null | head -n1)"; \
    [ -n "$KEYTOOL" ] || { echo 'ERROR: keytool not found in image' >&2; exit 1; }; \
    echo "Using keytool: $KEYTOOL"; \
    mkdir -p /tmp/.android; \
    "$KEYTOOL" -genkeypair -noprompt \
      -alias androiddebugkey -keypass android -storepass android \
      -keystore /tmp/.android/debug.keystore \
      -dname 'CN=Android Debug,O=Android,C=US' \
      -keyalg RSA -keysize 2048 -validity 10000; \
    chmod -R 0777 /tmp/.android

COPY build-apk.sh /usr/local/bin/build-apk.sh
RUN chmod +x /usr/local/bin/build-apk.sh

WORKDIR /workspace
ENTRYPOINT ["/usr/local/bin/build-apk.sh"]
