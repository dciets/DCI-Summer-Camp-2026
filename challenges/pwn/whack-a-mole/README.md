# Nanogames (Whack-A-Mole)

## Build

```bash
export TARGET=whack-a-mole
```

### Server

Build server container:

```bash
cp server/.env.example server/.env # Optional: edit if you want
docker build -t $TARGET -f server/Dockerfile server
```

### Client

Before being able to build the client, the server needs to be deployed since you will need information from the server to build the client.

```bash
cp client/.env.example client/.env # REQUIRED: Edit the missing values in client/.env
docker build -t $TARGET-builder -f client/Dockerfile client
docker run --rm --user $(id -u):$(id -g) -v "$(pwd)":/workspace $TARGET-builder
```

After running the previous commands, the APK will be built at ./output/$TARGET.apk
