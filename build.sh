#!/usr/bin/env bash
# Build Type 55 on macOS (and Linux). Windows uses build.bat.
set -euo pipefail

cd "$(dirname "$0")"

BUILD_DIR="${BUILD_DIR:-build}"
CONFIG="${CONFIG:-Release}"

# Universal binary by default on Apple Silicon; override with ARCHS=x86_64.
if [[ "$(uname -s)" == "Darwin" ]]; then
    ARCHS="${ARCHS:-$(uname -m)}"
else
    ARCHS=""
fi

if ! command -v cmake >/dev/null 2>&1; then
    echo "cmake not found. Install with: brew install cmake ninja" >&2
    exit 1
fi

CONFIGURE_ARGS=(-S . -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE="$CONFIG")

if [[ -n "$ARCHS" ]]; then
    CONFIGURE_ARGS+=(-DCMAKE_OSX_ARCHITECTURES="$ARCHS")
fi

cmake "${CONFIGURE_ARGS[@]}"
cmake --build "$BUILD_DIR" --config "$CONFIG"

echo
echo "Build complete."
echo "VST3:       $BUILD_DIR/Type55_artefacts/$CONFIG/VST3/Type 55.vst3"
if [[ "$(uname -s)" == "Darwin" ]]; then
    echo "AU:         $BUILD_DIR/Type55_artefacts/$CONFIG/AU/Type 55.component"
fi
echo "Standalone: $BUILD_DIR/Type55_artefacts/$CONFIG/Standalone/Type 55.app"
