#!/bin/bash
DOCKER_BUILDKIT=1 docker build -f DockerfileExportGLIBC --target export --output type=local,dest=. .