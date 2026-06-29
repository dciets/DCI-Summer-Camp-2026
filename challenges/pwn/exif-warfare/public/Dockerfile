FROM php@sha256:7bd5ed8988462e39498275924dc5b034fab5b8cd16819d113b311db226486de5

RUN apt-get update && apt-get install -y socat libpng16-16

# Install debug dependencies :)
#RUN apt-get update && apt-get install -y \
#    libpng-dev libgif-dev gdb gdbserver \
#    libxml2-dev libsqlite3-dev libssl-dev libcurl4-openssl-dev \
#    libreadline-dev libonig-dev libzip-dev zlib1g-dev \
#    libargon2-dev libsodium-dev libedit-dev

# For symbols of php :)
#RUN docker-php-source extract && \
#    cd /usr/src/php && \
#    ./configure $(php-config --configure-options) \
#        CFLAGS="-g3 -fstack-protector-strong -fpic -fpie -O2 -D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64" \
#        CXXFLAGS="-g3 -fstack-protector-strong -fpic -fpie -O2 -D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64" && \
#    make -j$(nproc) && make install && \
#    docker-php-source delete

RUN mkdir /app 
WORKDIR /app
COPY ./app/ .

EXPOSE 8000

CMD ["./start.sh"]
