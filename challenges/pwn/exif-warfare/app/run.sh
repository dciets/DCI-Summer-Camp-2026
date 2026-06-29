docker build -t php-challenge:latest -f Dockerfile . && \
docker rm -f php-challenge > /dev/null 2>&1 || true && \
docker run -d \
    --name php-challenge \
    -p 8000:8000 \
    php-challenge:latest