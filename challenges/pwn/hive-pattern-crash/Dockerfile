FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y socat && \
    rm -rf /var/lib/apt/lists/*

RUN useradd -m ctf

WORKDIR /app

COPY ./src/ .

RUN chmod +x start.sh chall

USER ctf

EXPOSE 8888

CMD ["./start.sh"]