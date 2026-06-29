#!/bin/sh

while :; do
    socat -dd -T1800 tcp-l:8080,reuseaddr,fork,keepalive, exec:"/app/credential_access_client,pty",stderr
done

