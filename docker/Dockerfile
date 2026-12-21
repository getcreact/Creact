FROM ubuntu:24.04

ARG BUN_VERSION=1.3.14

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        ninja-build \
        git \
        ca-certificates \
        curl \
        clang \
        unzip \
        pkg-config \
        libdbus-1-dev \
        libudev-dev \
        libasound2-dev \
        libpulse-dev \
        libdrm-dev \
        libgbm-dev \
        libegl1-mesa-dev \
        libgles2-mesa-dev \
        glslc \
    && rm -rf /var/lib/apt/lists/*

RUN curl -fsSL https://bun.sh/install | bash -s "bun-v${BUN_VERSION}" \
    && ln -s /root/.bun/bin/bun /usr/local/bin/bun

WORKDIR /work

COPY package.json bun.lock bunfig.toml ./
COPY compiler/runtime-js/package.json compiler/runtime-js/
COPY compiler/vite-plugin-creact/package.json compiler/vite-plugin-creact/
RUN bun install --frozen-lockfile

COPY . .

RUN bun run build:tooling

RUN cmake -S . -B build -G Ninja \
        -DCMAKE_C_COMPILER="clang" \
        -DCMAKE_CXX_COMPILER="clang++" \
        -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DCREACT_BUILD_TESTS=ON \
        -DSDL_X11=OFF \
        -DSDL_WAYLAND=OFF \
        -DSDL_UNIX_CONSOLE_BUILD=ON \
    && cmake --build build -j

CMD ["bash", "-eu", "-o", "pipefail", "-c", "ctest --test-dir build --output-on-failure --no-tests=error && bun run test"]
