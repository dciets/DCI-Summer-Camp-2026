#!/usr/bin/env bash

set -euo pipefail

REPO_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
DOCS_DIR="${REPO_DIR}/docs"
IMAGE_NAME="nanotech-latex"
TEX_FILE="NanoCOM-Sender-Datasheet.tex"

for command in python3 docker; do
    if ! command -v "${command}" >/dev/null 2>&1; then
        printf 'Error: required command not found: %s\n' "${command}" >&2
        exit 1
    fi
done

printf 'Generating LaTeX source from INTEROPERABILITY.md...\n'
python3 "${DOCS_DIR}/build_latex_datasheet.py"

printf 'Building LaTeX Docker image...\n'
docker build \
    --tag "${IMAGE_NAME}" \
    --file "${DOCS_DIR}/Dockerfile.latex" \
    "${DOCS_DIR}"

printf 'Compiling PDF...\n'
docker run --rm \
    --volume "${DOCS_DIR}:/docs" \
    "${IMAGE_NAME}" \
    "${TEX_FILE}"

printf 'Generated %s\n' "${DOCS_DIR}/NanoCOM-Sender-Datasheet.pdf"
