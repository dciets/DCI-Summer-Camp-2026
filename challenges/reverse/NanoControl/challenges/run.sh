#!/bin/sh

cleanup() {
    echo "Cleaning up..."
    docker compose down -v
}

trap cleanup INT TERM

docker compose up --build