#!/usr/bin/env bash
# Run scripts/release-check.sh in the docker/release-check image.
#
#   scripts/release-check-docker.sh [stage...]   same stages as release-check.sh (default: all)
#
# FUZZ_SECONDS and JOBS pass through. OUT defaults to build-release-check-docker, so these builds don't share a CMake
# cache with native runs of the script. Maven and pip downloads persist in the yadnp3-release-check-cache volume.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
IMAGE=${IMAGE:-yadnp3-release-check}

docker build -t "$IMAGE" "$ROOT/docker/release-check"

# the checkout is mounted at its host path so paths in logs and reports match the host's
# SYS_PTRACE: LeakSanitizer stops the process's threads with ptrace, which some seccomp profiles refuse
exec docker run --rm \
    --user "$(id -u):$(id -g)" \
    --cap-add SYS_PTRACE \
    -v "$ROOT:$ROOT" -w "$ROOT" \
    -v yadnp3-release-check-cache:/cache \
    -e OUT="${OUT:-$ROOT/build-release-check-docker}" \
    -e FUZZ_SECONDS -e JOBS \
    "$IMAGE" scripts/release-check.sh "$@"
