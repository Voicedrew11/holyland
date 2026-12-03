#!/usr/bin/env bash
# The macOS release (Apple Silicon; docs/port/LAUNCHER.md, "Releases", docs/port/MACOS.md):
# dist/<NAME>-<version>-macos-arm64.zip (names from packaging/package.env), holding <NAME>.app:
#
#   Contents/MacOS/<APP_ID>            the launcher (built here with the release's own CMake and Ninja, Apple's clang)
#   Contents/Frameworks/libSDL3.0.dylib the launcher's SDL3
#   Contents/Resources/content/        the game's source (with its macOS shaders made: macos_shaders/), the tools,
#                                      manifest.txt
#   Contents/Resources/<APP_ID>.icns   the icon; Contents/Info.plist
#
# The app is signed ad hoc (Apple Silicon runs no unsigned code), not with a Developer ID nor notarized: a player
# opens it the first time from System Settings > Privacy & Security > Open Anyway.
#
# Runs on a Mac (CI: macos-15) with Apple's Command Line Tools, glslangValidator and python3 (the macOS shaders).
# The game's tree needs its submodules (CLAUDE.md), not a configure.
#
#   packaging/macos/build-macos.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
# shellcheck disable=SC1091
. "$ROOT/packaging/package.env"
OUT="${OUT:-$ROOT/dist}"
STAGE="$OUT/macos-arm64"
VERSION="${VERSION:-$(bash "$ROOT/tools/version.sh")}"
APP="$STAGE/$NAME.app"
CONTENT="$APP/Contents/Resources/content"
MACOS_MIN=13.0
GLSLANG="${GLSLANG:-$(command -v glslangValidator || true)}"
[ -x "$GLSLANG" ] || { echo "build-macos.sh: glslangValidator is needed (brew install glslang)" >&2; exit 1; }

rm -rf "$STAGE"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Frameworks" "$APP/Contents/Resources"
echo "==> the game's source and the tools"
"$ROOT/packaging/payload.sh" "$CONTENT"
# the renderers' shaders as macOS's build makes them (CMakeLists.txt, KF4_MACOS_SHADERS), from the release's own
# source: a player's Mac then needs neither glslang nor Python
mkdir -p "$CONTENT/src/macos_shaders"
python3 "$CONTENT/src/tools/build_shaders.py" --glslang "$GLSLANG" --define PCR_MOLTENVK \
    --pc-out "$CONTENT/src/macos_shaders/pcr_shaders.h" --scene-out "$CONTENT/src/macos_shaders/scn_shaders.h"
"$ROOT/packaging/macos/toolchain.sh" "$CONTENT"
T="$CONTENT/toolchain"

echo "==> the launcher, with the release's tools"
B="$ROOT/out/launcher-release-macos"
rm -rf "$B"
"$T/cmake/bin/cmake" -G Ninja -S "$ROOT/launcher" -B "$B" -DCMAKE_MAKE_PROGRAM="$T/ninja/ninja" \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOS_MIN" -DSDL3_DIR="$T/SDL3/lib/cmake/SDL3" \
    -DCMAKE_BUILD_RPATH="@executable_path/../Frameworks" -DCMAKE_BUILD_TYPE=Release -DHOLYLAND_VERSION="$VERSION" \
    -DLAUNCHER_TESTS=OFF >/dev/null
"$T/cmake/bin/cmake" --build "$B"
cp "$B/$APP_ID" "$APP/Contents/MacOS/"
cp "$T/SDL3/lib/libSDL3.0.dylib" "$APP/Contents/Frameworks/"
# (only the bundle's own run path: the build machine's SDL3 folder taken out)
for rpath in $(otool -l "$APP/Contents/MacOS/$APP_ID" | awk '/LC_RPATH/ { getline; getline; print $2 }'); do
    [ "$rpath" = "@executable_path/../Frameworks" ] || install_name_tool -delete_rpath "$rpath" "$APP/Contents/MacOS/$APP_ID"
done
cp "$ROOT/LICENSE" "$APP/Contents/Resources/LICENSE.txt"

echo "==> the icon and Info.plist"
ICONSET="$(mktemp -d)/$APP_ID.iconset"
mkdir -p "$ICONSET"
for size in 16 32 128 256 512; do
    sips -z $size $size "$ROOT/packaging/shared/holyland.png" --out "$ICONSET/icon_${size}x${size}.png" >/dev/null
    sips -z $((size * 2)) $((size * 2)) "$ROOT/packaging/shared/holyland.png" \
        --out "$ICONSET/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$ICONSET" -o "$APP/Contents/Resources/$APP_ID.icns"
cat > "$APP/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>$NAME</string>
    <key>CFBundleDisplayName</key><string>$DISPLAY_NAME</string>
    <key>CFBundleIdentifier</key><string>io.github.voicedrew11.$APP_ID</string>
    <key>CFBundleExecutable</key><string>$APP_ID</string>
    <key>CFBundleIconFile</key><string>$APP_ID</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>${VERSION:-0}</string>
    <key>CFBundleVersion</key><string>${VERSION:-0}</string>
    <key>LSMinimumSystemVersion</key><string>$MACOS_MIN</string>
    <key>LSArchitecturePriority</key><array><string>arm64</string></array>
    <key>LSApplicationCategoryType</key><string>public.app-category.role-playing-games</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
EOF

"$ROOT/packaging/manifest.sh" "$CONTENT"
# one past date on every file (as the Windows zip's, build-windows.sh): nothing the build reads is newer than what it
# writes, whatever the time zone the zip is opened in
find "$STAGE" -exec touch -h -t 202001010000.00 {} +

echo "==> signed ad hoc"
codesign --force --deep --sign - "$APP"
codesign --verify --deep --strict "$APP"

echo "==> the zip"
ZIP="$OUT/$NAME-$VERSION-macos-arm64.zip"
rm -f "$ZIP"
ditto -c -k --sequesterRsrc --keepParent "$APP" "$ZIP"
echo "zip: $ZIP ($(du -h "$ZIP" | cut -f1))"
