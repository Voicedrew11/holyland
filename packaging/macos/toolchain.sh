#!/usr/bin/env bash
# CONTENT/toolchain/ for macOS (Apple Silicon; docs/port/LAUNCHER.md, "The tools"), from packaging/toolchain.lock:
#
#   cmake/       CMake's release (bin, share); ninja/ninja, Ninja's
#   SDL3/        SDL3 built here from its source (arm64, macOS 13 and later): the build links with it, and
#                lib/libSDL3.0.dylib goes beside kf4
#   MoltenVK/    MoltenVK's release: libMoltenVK.dylib goes beside kf4 (port/platform/vulkan_library_macos.c)
#   ID           names these tools in the build key: change it whenever any of them changes
#
# The compiler is not shipped: Apple's Command Line Tools (clang and the macOS SDK, which may not be redistributed),
# which the launcher asks the player to install when they are missing (launcher/platform/macos.cpp).
#
# Runs on a Mac with the Command Line Tools (CI: macos-15), bash, curl, tar and unzip.
#
#   packaging/macos/toolchain.sh CONTENT
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CONTENT="${1:?usage: packaging/macos/toolchain.sh CONTENT}"
mkdir -p "$CONTENT"
CONTENT="$(cd "$CONTENT" && pwd)" # (absolute: CMake's test builds run elsewhere)
OUT="$CONTENT/toolchain"
ID="macos-1 cmake-3.31.6 ninja-1.12.1 sdl-3.4.20 moltenvk-1.4.2 macos-13.0"
MACOS_MIN=13.0
fetch() { "$ROOT/packaging/fetch.sh" "$1"; }

rm -rf "$OUT"
mkdir -p "$OUT" "$ROOT/out"
WORK="$(mktemp -d "$ROOT/out/toolchain-work.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT

echo "==> CMake and Ninja"
tar -xzf "$(fetch cmake-macos)" -C "$WORK"
CM="$WORK/cmake-3.31.6-macos-universal/CMake.app/Contents"
mkdir -p "$OUT/cmake"
cp -R "$CM/bin" "$CM/share" "$OUT/cmake/"
rm -rf "$OUT/cmake/bin/cmake-gui" "$OUT/cmake/bin/ccmake" "$OUT/cmake/share/doc" "$OUT/cmake/share/cmake-3.31/Help" \
    "$OUT/cmake/share/vim" "$OUT/cmake/share/emacs" "$OUT/cmake/share/aclocal" "$OUT/cmake/share/bash-completion"
mkdir -p "$OUT/ninja"
unzip -q -o "$(fetch ninja-macos)" -d "$OUT/ninja"
chmod +x "$OUT/ninja/ninja"

echo "==> MoltenVK"
tar -xf "$(fetch moltenvk-macos)" -C "$WORK"
mkdir -p "$OUT/MoltenVK"
cp "$WORK/MoltenVK/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib" "$WORK/MoltenVK/LICENSE" "$OUT/MoltenVK/"

echo "==> SDL3 (arm64, macOS $MACOS_MIN and later)"
tar -xzf "$(fetch sdl3-source)" -C "$WORK"
"$OUT/cmake/bin/cmake" -G Ninja -S "$WORK/SDL3-3.4.20" -B "$WORK/sdl-build" -DCMAKE_MAKE_PROGRAM="$OUT/ninja/ninja" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOS_MIN" \
    -DCMAKE_INSTALL_PREFIX="$OUT/SDL3" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF \
    -DSDL_EXAMPLES=OFF > "$WORK/sdl-configure.log" 2>&1 || { tail -40 "$WORK/sdl-configure.log" >&2; exit 1; }
"$OUT/cmake/bin/cmake" --build "$WORK/sdl-build" >/dev/null
"$OUT/cmake/bin/cmake" --install "$WORK/sdl-build" >/dev/null
rm -rf "$OUT/SDL3/share" "$OUT/SDL3/lib/pkgconfig"
cp "$WORK/SDL3-3.4.20/LICENSE.txt" "$OUT/SDL3/"

# (an executable needs a signature on Apple Silicon: the releases' are signed, SDL3's is ad hoc from the linker)
echo "$ID" > "$OUT/ID"
echo "done: $OUT ($(du -sh "$OUT" | cut -f1))"
