FROM ubuntu:20.04 AS builder
WORKDIR /build

COPY launcher_client.c .

RUN apt-get update && apt-get install -y gcc
RUN gcc -O2 -fstack-protector-all -D_FORTIFY_SOURCE=3 -fstack-clash-protection -fcf-protection=full -fpie -pie -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -s launcher_client.c -o credential_access_client

FROM ubuntu:20.04
WORKDIR /app

COPY run.sh .
COPY --from=builder /build/credential_access_client .
RUN apt-get update && apt-get install -y socat
USER nobody

EXPOSE 8080
CMD ["./run.sh"]