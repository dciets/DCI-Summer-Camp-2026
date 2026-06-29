FROM ubuntu:20.04 AS builder
WORKDIR /build

COPY application_client.c .

RUN apt-get update && apt-get install -y build-essential

RUN gcc -O2 -fstack-protector-all -D_FORTIFY_SOURCE=3 -fpie -pie -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -s application_client.c -o nanocontrol

FROM ubuntu:20.04
WORKDIR /app
COPY --from=builder /build/nanocontrol .

RUN apt-get update && apt-get install -y socat

USER nobody
COPY run.sh .
EXPOSE 8080

CMD ["./run.sh"]
