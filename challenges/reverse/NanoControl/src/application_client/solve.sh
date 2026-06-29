#!/bin/bash
docker build -f Dockerfile.Debug --tag=mewp . 
docker run --cap-add=SYS_PTRACE --security-opt seccomp=unconfined -p 31337:31337 -p 9999:9999 mewp &
sleep 0.1
python solve.py