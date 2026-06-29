# Wordle (Level 2)

## Prerequisites

Follow setup instructions [here](../../../solve/README.md).

## Recon

1. With the same setup as level 1 (mitmproxy running), start level 2
2. Notice: "HTTPS request failed"

Level 2 enforces HTTPS and our mitmproxy certificate is not trusted by the client!

## Solve

Install mitmproxy CA certificate: Since Android 7, apps ignore user provided certificates, so we need to place our certificate in the system certificate store. How to do that depends on which image you are running. This writeup assume you are using the `system-images;android-34;google_apis;x86_64` image. For other images, you can try to follow the instructions [here](https://docs.mitmproxy.org/stable/howto/install-system-trusted-ca-android/).

On `android-34` the system store lives in the Conscrypt APEX (`/apex/com.android.conscrypt/cacerts`), so we overlay it with a copy that includes our certificate:

```bash
# Stage the CA cert under the name Android expects (<subject_hash_old>.0)
MITMPROXY_CA="$HOME/.mitmproxy/mitmproxy-ca-cert.cer"
HASH=$(openssl x509 -inform PEM -subject_hash_old -noout -in $MITMPROXY_CA) # update path to your mitmproxy certificate
adb root
adb push "$MITMPROXY_CA" /data/local/tmp/$HASH.0

# Add it to the system store in every mount namespace (emulator booted with -writable-system)
adb shell '
APEX=/apex/com.android.conscrypt/cacerts
CTX=$(ls -Z $APEX | head -1 | cut -d" " -f1)
mkdir -p /data/local/tmp/cacerts
cp $APEX/* /data/local/tmp/cacerts/
cp /data/local/tmp/*.0 /data/local/tmp/cacerts/
chown root:root /data/local/tmp/cacerts/* && chmod 644 /data/local/tmp/cacerts/*
for p in /proc/[0-9]*; do
  nsenter --mount=$p/ns/mnt -- sh -c "mount -t tmpfs tmpfs $APEX && cp /data/local/tmp/cacerts/* $APEX/ && chmod 644 $APEX/* && chcon $CTX $APEX/*" 2>/dev/null
done
'

# if you are running the emulator in the docker container, you may have to restart scrcpy:
# scrcpy --no-audio > scrcpy.log 2>&1 &
```

Restart level 2, check `mitm.log` for the secret word: win the game!

