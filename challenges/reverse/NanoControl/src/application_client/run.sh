#!/bin/sh

while :; do
    socat -dd -T1800 tcp-l:8080,reuseaddr,fork,keepalive, exec:"/app/nanocontrol,pty",stderr
done