FROM debian:bookworm-slim

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    g++ \
    git \
    curl \
    zip \
    unzip \
    tar \
    pkg-config \
    ca-certificates \
    linux-libc-dev \
    cmake && \
    # Clean up apt cache to keep the image size down.
    rm -rf /var/lib/apt/lists/*

RUN git clone https://github.com/microsoft/vcpkg.git /opt/vcpkg && \
    /opt/vcpkg/bootstrap-vcpkg.sh

RUN git -C /opt/vcpkg pull || true

RUN /opt/vcpkg/vcpkg install grpc protobuf
RUN /opt/vcpkg/vcpkg install redis-plus-plus
ENV VCPKG_TOOLCHAIN_FILE=/opt/vcpkg/scripts/buildsystems/vcpkg.cmake
ENV PKG_CONFIG_PATH=/opt/vcpkg/installed/x64-linux/lib/pkgconfig:/opt/vcpkg/installed/x64-linux/debug/lib/pkgconfig:${PKG_CONFIG_PATH}
WORKDIR /app
COPY .. .

RUN echo "--- Searching for redis files in /opt/vcpkg ... ---" && \
    find /opt/vcpkg -type f \( -iname '*redis*' -o -iname '*redis*Config.cmake' -o -iname '*redis*.pc' \) -print | sed -n '1,200p'

RUN pkg-config --modversion redis++ || true
RUN cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=${VCPKG_TOOLCHAIN_FILE} && cmake --build build

CMD ["./build/rate_limiter_server"]