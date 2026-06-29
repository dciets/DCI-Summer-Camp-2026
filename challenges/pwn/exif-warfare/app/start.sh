#!/bin/bash
while true; do
    socat TCP-LISTEN:8000,reuseaddr \
        EXEC:"php -dextension=/app/metadata_reader.so -ddisplay_errors=0 ./challenge.php"
done