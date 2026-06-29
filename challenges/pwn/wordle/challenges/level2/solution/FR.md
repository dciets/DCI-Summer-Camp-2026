# Wordle (Niveau 2)

## Prérequis

Suivez les instructions d'installation [ici](../../../solve/README.md).

## Reconnaissance

1. Avec la même configuration qu'au niveau 1 (mitmproxy en cours d'exécution), démarrez le niveau 2
2. Remarquez : « HTTPS request failed »

Le niveau 2 impose le HTTPS et notre certificat mitmproxy n'est pas approuvé par le client !

## Solution

Installez le certificat CA de mitmproxy : depuis Android 7, les applications ignorent les certificats fournis par l'utilisateur, il faut donc placer notre certificat dans le magasin de certificats système. La façon de procéder dépend de l'image que vous utilisez. Ce writeup suppose que vous utilisez l'image `system-images;android-34;google_apis;x86_64`. Pour les autres images, vous pouvez essayer de suivre les instructions [ici](https://docs.mitmproxy.org/stable/howto/install-system-trusted-ca-android/).

Sur `android-34`, le magasin système se trouve dans l'APEX Conscrypt (`/apex/com.android.conscrypt/cacerts`), on le recouvre donc d'une copie contenant notre certificat :

```bash
# Préparer le certificat CA sous le nom attendu par Android (<subject_hash_old>.0)
MITMPROXY_CA="$HOME/.mitmproxy/mitmproxy-ca-cert.cer"
HASH=$(openssl x509 -inform PEM -subject_hash_old -noout -in $MITMPROXY_CA) # adaptez le chemin vers votre certificat mitmproxy
adb root
adb push "$MITMPROXY_CA" /data/local/tmp/$HASH.0

# L'ajouter au magasin système dans chaque espace de noms de montage (émulateur démarré avec -writable-system)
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

# si vous exécutez l'émulateur dans le conteneur docker, vous devrez peut-être redémarrer scrcpy :
# scrcpy --no-audio > scrcpy.log 2>&1 &
```

Relancez le niveau 2, cherchez le mot secret dans `mitm.log` : gagnez la partie !
