# Toolchain for scripts/release-check.sh, so the full gate (including the fuzz stage CI leaves out) runs without
# installing clang, compiler-rt, a JDK and Maven on the host. Same base and JDK as the release-check CI job.
#
# The image holds only tools: the checkout is mounted at run time. Use scripts/release-check-docker.sh rather than
# running it by hand.
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# clang + libclang-rt-dev: libFuzzer and the ASan/UBSan runtimes for the fuzz stage
# git + ca-certificates: CMake FetchContent pulls asio, exe4cpp, ser4cpp and Catch2
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        clang \
        cmake \
        git \
        libclang-rt-dev \
        libssl-dev \
        maven \
        openjdk-17-jdk-headless \
        python3 \
        python3-dev \
        python3-venv \
    && rm -rf /var/lib/apt/lists/*

# the container runs as the caller's uid so the build output in the mounted checkout stays theirs; that uid has no
# home, so Maven and pip get a world-writable one, which the wrapper backs with a volume to keep their downloads
ENV HOME=/cache
# Java takes user.home from the passwd entry, not $HOME, and uid 1000 is the image's ubuntu user
ENV MAVEN_OPTS=-Duser.home=/cache
RUN mkdir -m 1777 /cache \
    && git config --system --add safe.directory '*'
