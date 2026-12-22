FROM mcr.microsoft.com/devcontainers/cpp:1-ubuntu-24.04

LABEL org.opencontainers.image.source="https://github.com/machframework/mach"

ARG MACH_VERSION=1.1.0
ARG BOOST_VERSION=1.92.0

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ca-certificates \
        curl \
        git \
        ninja-build \
        pkg-config \
        libfmt-dev \
        libspdlog-dev \
        nlohmann-json3-dev \
    && rm -rf /var/lib/apt/lists/*

# Keep the exact Boost version used by Mach's CMake FetchContent fallback in the image.
RUN curl -fsSL "https://archives.boost.io/release/${BOOST_VERSION}/source/boost_1_92_0.tar.gz" \
        -o /tmp/boost.tar.gz \
    && mkdir -p /opt/boost-src \
    && tar -xzf /tmp/boost.tar.gz --strip-components=1 -C /opt/boost-src \
    && rm /tmp/boost.tar.gz

# Install the Mach CLI so Codespaces can create and run projects immediately.
RUN curl -fsSL \
        "https://github.com/machframework/mach/releases/download/v${MACH_VERSION}/mach_${MACH_VERSION}_amd64.deb" \
        -o /tmp/mach.deb \
    && apt-get update \
    && apt-get install -y /tmp/mach.deb \
    && rm -f /tmp/mach.deb \
    && rm -rf /var/lib/apt/lists/*

