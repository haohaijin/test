#!/bin/bash
# ============================================================
#  uavDemo Linux Build Script
#  Usage:
#    chmod +x build_linux.sh
#    ./build_linux.sh                  # use system Qt5
#    ./build_linux.sh /opt/qt5.12      # use custom Qt5 path
#    ./build_linux.sh docker           # build via Docker
# ============================================================
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build_linux"
OUTPUT_DIR="$SCRIPT_DIR/output_linux"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

info()  { echo -e "${GREEN}[INFO]${NC} $1"; }
warn()  { echo -e "${YELLOW}[WARN]${NC} $1"; }
error() { echo -e "${RED}[ERROR]${NC} $1"; exit 1; }

# ── Docker mode ──
if [ "$1" = "docker" ]; then
    info "Building via Docker..."
    docker build -t uavdemo-linux -f "$SCRIPT_DIR/Dockerfile" "$SCRIPT_DIR" || \
        error "Docker build failed"
    # Extract output
    CID=$(docker create uavdemo-linux)
    rm -rf "$OUTPUT_DIR"
    docker cp "$CID:/output" "$OUTPUT_DIR"
    docker rm "$CID"
    info "Linux build output: $OUTPUT_DIR"
    ls -la "$OUTPUT_DIR/bin/" "$OUTPUT_DIR/lib/" 2>/dev/null
    exit 0
fi

# ── Check dependencies ──
command -v cmake >/dev/null 2>&1  || error "cmake not found. Install: sudo apt install cmake"
command -v qmake >/dev/null 2>&1  || warn "qmake not found (Qt5 may be missing)"

# ── Set Qt5 path ──
if [ -n "$1" ]; then
    export QT_ROOT_DIR="$1"
    info "Using custom Qt5: $QT_ROOT_DIR"
fi

# ── Clean & Configure ──
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"

info "Configuring..."
cd "$BUILD_DIR"
cmake "$SCRIPT_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$OUTPUT_DIR" \
    || error "CMake configuration failed"

# ── Build ──
info "Building (using $(nproc) parallel jobs)..."
make -j$(nproc) || error "Build failed"

# ── Install ──
info "Installing to $OUTPUT_DIR ..."
make install 2>/dev/null || true

# ── Collect binaries ──
mkdir -p "$OUTPUT_DIR/bin" "$OUTPUT_DIR/lib"
cp -f "$BUILD_DIR/bin/uavDemo" "$OUTPUT_DIR/bin/" 2>/dev/null || true
cp -f "$BUILD_DIR/lib/libuavAlgorithm.so" "$OUTPUT_DIR/lib/" 2>/dev/null || true
cp -f "$BUILD_DIR/lib/libdynamicui.so" "$OUTPUT_DIR/lib/" 2>/dev/null || true

# ── Result ──
info "============================================"
info " Build complete!"
info " Executable: $OUTPUT_DIR/bin/uavDemo"
info " Libraries:  $OUTPUT_DIR/lib/"
info "============================================"
ls -lh "$OUTPUT_DIR/bin/" "$OUTPUT_DIR/lib/" 2>/dev/null

# Run ldd check
echo ""
info "Dependency check (ldd):"
if command -v ldd >/dev/null 2>&1; then
    ldd "$OUTPUT_DIR/bin/uavDemo" 2>/dev/null || true
fi
