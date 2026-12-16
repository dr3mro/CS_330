#!/usr/bin/env bash
# build.sh - build and package Breakout (OpenGL2DGame) for macOS and Windows.
#
#   ./build.sh            macOS .app + Windows .exe        -> dist/
#   ./build.sh mac        dist/Breakout-macOS.zip           (universal arm64 + x86_64)
#   ./build.sh windows    dist/Breakout-Windows-x64.zip     (MinGW-w64 cross build)
#   ./build.sh debug      debug build for this machine      -> build/debug
#   ./build.sh run        release build for this machine and run it
#   ./build.sh clean      delete build/{macos,windows,host,debug} and dist/
#
# Needs: brew install cmake ninja mingw-w64
#
# Uses the project's own CMakeLists.txt unchanged. Optional extras that would
# link to Homebrew dylibs (FreeType: zlib/png/bzip2/brotli/harfbuzz,
# miniaudio: vorbis/opus) are switched off so the packages run on any machine.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TARGET="OpenGL2DGame"     # CMake target / executable name
NAME="Breakout"           # name used for the packages
BUILD="$ROOT/build"
DIST="$ROOT/dist"
ASSETS=(shaders textures levels audio fonts)
JOBS="$( (command -v nproc >/dev/null && nproc) || sysctl -n hw.ncpu 2>/dev/null || echo 4)"

info() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }
fail() { printf '\033[1;31merror:\033[0m %s\n' "$*" >&2; exit 1; }
need() { command -v "$1" >/dev/null 2>&1 || fail "'$1' not found. $2"; }

COMMON_FLAGS=(
    -G Ninja
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
    -DBUILD_SHARED_LIBS=OFF
    -DGLFW_BUILD_WAYLAND=OFF
    -DFT_DISABLE_ZLIB=TRUE
    -DFT_DISABLE_BZIP2=TRUE
    -DFT_DISABLE_PNG=TRUE
    -DFT_DISABLE_HARFBUZZ=TRUE
    -DFT_DISABLE_BROTLI=TRUE
    -DMINIAUDIO_NO_LIBVORBIS=ON
    -DMINIAUDIO_NO_LIBOPUS=ON
)

cmake_build() {   # $1 = build dir, $2 = build type, rest = extra cmake args
    local dir="$BUILD/$1" type="$2"; shift 2
    info "Configuring $1 ($type)"
    cmake -S "$ROOT" -B "$dir" -DCMAKE_BUILD_TYPE="$type" "${COMMON_FLAGS[@]}" "$@"
    info "Building $1"
    cmake --build "$dir" --parallel "$JOBS"
}

package_mac() {
    [[ "$(uname -s)" == "Darwin" ]] || fail "the macOS package must be built on a Mac"
    cmake_build macos Release \
        -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0

    local app="$BUILD/macos/$TARGET.app"
    [[ -d "$app" ]] || fail "missing $app"

    info "Signing $TARGET.app (ad-hoc)"
    codesign --force --deep --sign - "$app"

    mkdir -p "$DIST"
    local out="$DIST/$NAME-macOS.zip"
    rm -f "$out"
    ditto -c -k --keepParent "$app" "$out"
    info "Created ${out#$ROOT/}"
}

package_windows() {
    need x86_64-w64-mingw32-g++ "Install it with: brew install mingw-w64"
    cmake_build windows Release \
        -DCMAKE_SYSTEM_NAME=Windows \
        -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
        -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
        -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
        -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres \
        -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
        -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
        -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
        -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY \
        "-DCMAKE_EXE_LINKER_FLAGS=-static -static-libgcc -static-libstdc++ -mwindows"

    local exe="$BUILD/windows/$TARGET.exe"
    [[ -f "$exe" ]] || fail "missing $exe"

    local stage="$BUILD/package/$NAME-Windows-x64"
    info "Assembling $NAME-Windows-x64"
    rm -rf "$stage"
    mkdir -p "$stage"
    cp "$exe" "$stage/$NAME.exe"
    x86_64-w64-mingw32-strip "$stage/$NAME.exe" 2>/dev/null || true
    for a in "${ASSETS[@]}"; do cp -R "$ROOT/$a" "$stage/"; done

    mkdir -p "$DIST"
    local out="$DIST/$NAME-Windows-x64.zip"
    rm -f "$out"
    (cd "$BUILD/package" && zip -qr "$out" "$NAME-Windows-x64")
    info "Created ${out#$ROOT/}"
}

run_host() {
    cmake_build host Release
    if [[ "$(uname -s)" == "Darwin" ]]; then
        open -W "$BUILD/host/$TARGET.app" 2>/dev/null || "$BUILD/host/$TARGET.app/Contents/MacOS/$TARGET"
    else
        "$BUILD/host/$TARGET"
    fi
}

need cmake "Install it with: brew install cmake"
need ninja "Install it with: brew install ninja"

case "${1:-all}" in
    mac|macos)   package_mac ;;
    win|windows) package_windows ;;
    all)
        if [[ "$(uname -s)" == "Darwin" ]]; then package_mac; fi
        package_windows
        ;;
    debug)       cmake_build debug Debug ;;
    run)         run_host ;;
    clean)
        rm -rf "$BUILD/macos" "$BUILD/windows" "$BUILD/host" "$BUILD/debug" "$BUILD/package" "$DIST"
        info "Cleaned"
        ;;
    -h|--help|help) sed -n '2,13p' "$0" | sed 's/^# \{0,1\}//' ;;
    *) fail "unknown command '$1' (use: mac, windows, all, debug, run, clean)" ;;
esac
