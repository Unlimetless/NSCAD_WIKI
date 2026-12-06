#!/usr/bin/env bash
set -euo pipefail

CONFIG="${1:-Release}"
BUILD_DIR="build/${CONFIG}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DIST_DIR="${ROOT}/../kernel-dist"
EMSDK_PATH="${EMSDK_PATH:-$HOME/emsdk}"

# Detect Operating System
OS_NAME="$(uname -s)"
case "${OS_NAME}" in
    Darwin*) PLATFORM="macos" ;;
    Linux*)  PLATFORM="linux" ;;
    *)       PLATFORM="unix" ;;
esac

echo "======================================================="
echo "  NSCAD Kernel - Multi-Platform Build (${PLATFORM} + WASM)"
echo "======================================================="

# --- 1. Native Build (Host: macOS / Linux) ---
echo ""
echo "[1/4] Configuring native build (${PLATFORM} - ${CONFIG})..."
cmake -B "${BUILD_DIR}" -S . -DCMAKE_BUILD_TYPE="${CONFIG}"

echo ""
echo "[2/4] Building native library and running tests..."
cmake --build "${BUILD_DIR}"
ctest --test-dir "${BUILD_DIR}" --output-on-failure

# --- 2. WebAssembly Build (Emscripten) ---
if [ -d "${EMSDK_PATH}" ]; then
    echo ""
    echo "[3/4] Building WebAssembly (wasm32) library (emsdk)..."
    cmake -B "build/emscripten" -S . \
        -DCMAKE_TOOLCHAIN_FILE="${EMSDK_PATH}/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake" \
        -DCMAKE_BUILD_TYPE=Release \
        -DNSCAD_BUILD_TESTS=OFF
    cmake --build "build/emscripten"
else
    echo ""
    echo "[3/4] [INFO] emsdk (${EMSDK_PATH}) not found, skipping WASM build."
fi

# --- 3. Universal SDK Packaging ---
echo ""
echo "[4/4] Packaging universal SDK ('${DIST_DIR}/')..."
mkdir -p "${DIST_DIR}/include" \
    "${DIST_DIR}/lib/macos" \
    "${DIST_DIR}/lib/linux" \
    "${DIST_DIR}/lib/windows" \
    "${DIST_DIR}/lib/wasm"

cmake --install "${BUILD_DIR}" --prefix "${DIST_DIR}"

# Host archive also sits in its platform slot. linux/ and windows/ stay
# empty when this host did not build them.
cp "${BUILD_DIR}/libnscad_kernel.a" "${DIST_DIR}/lib/${PLATFORM}/"
cp "${BUILD_DIR}/libnscad_kernel.a" "${DIST_DIR}/lib/libnscad_kernel.a"

# Web archive. The CMake package keeps lib/libkernel.a as the host library.
if [ -f "${ROOT}/build/emscripten/libnscad_kernel.a" ]; then
    cp "${ROOT}/build/emscripten/libnscad_kernel.a" "${DIST_DIR}/lib/wasm/"
fi

echo ""
echo "======================================================="
echo "[SUCCESS] Universal SDK is ready:"
echo "  -> ${DIST_DIR}/include/kernel.h (shared C++20 header)"
echo "  -> ${DIST_DIR}/lib/${PLATFORM}/libnscad_kernel.a (${PLATFORM} native library)"
if [ -f "${DIST_DIR}/lib/wasm/libkernel.a" ]; then
    echo "  -> ${DIST_DIR}/lib/wasm/libnscad_kernel.a (WebAssembly wasm32 library - double 64-bit)"
fi
echo "======================================================="
