# Multi-stage Docker build for uavDemo Linux version
# Build:  docker build -t uavdemo-build -f Dockerfile .
# Extract: docker run --rm -v $(pwd)/output:/output uavdemo-build

FROM ubuntu:20.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive

# Install build dependencies (Qt 5.12 from Ubuntu 20.04 repo)
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    qtbase5-dev \
    qt5-default \
    libqt5sql5-sqlite \
    zip \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace

# Copy source code
COPY CMakeLists.txt .
COPY algorithm/ ./algorithm/
COPY dynamicui/ ./dynamicui/
COPY src/ ./src/

# Configure and build
RUN mkdir build && cd build && \
    cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/output \
    && make -j$(nproc)

# Install to /output
RUN cd build && make install

# Package: copy libs to output/lib
RUN mkdir -p /output/bin /output/lib && \
    cp build/bin/uavDemo /output/bin/ && \
    cp build/lib/libuavAlgorithm.so /output/lib/ && \
    cp build/lib/libdynamicui.so /output/lib/

# Stamp version
RUN echo "Build date: $(date)" > /output/version.txt

FROM scratch
COPY --from=builder /output /output
