#!/usr/bin/env bash
# A player's macOS update, as the launcher makes it (docs/port/LAUNCHER.md, "Updates"; launcher/platform/macos.cpp's
# AppInstallation): OLD_ZIP's app installed in a folder of its own (a name with a space), NEW_ZIP served as a test's
# release (file://, its SHA256SUMS signed with a throwaway key: KF4_UPDATE_URL, KF4_UPDATE_KEY), the update asked
# for as the game's Update asks (update-request.json), and the old launcher started. Then checked: the app in the
# same place is NEW_ZIP's (its version, every file of its manifest), the new launcher started, and nothing left
# beside the app once it has (the old app, the download, the unpacked folder).
#
#   packaging/macos/update_test.sh OLD_ZIP NEW_ZIP
#
# Needs a window (the launcher's Updating page) and OpenSSL 3 (Homebrew's openssl@3: tools/release_sign.sh).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OLD_ZIP="$(cd "$(dirname "${1:?usage: update_test.sh OLD_ZIP NEW_ZIP}")" && pwd)/$(basename "$1")"
NEW_ZIP="$(cd "$(dirname "${2:?usage: update_test.sh OLD_ZIP NEW_ZIP}")" && pwd)/$(basename "$2")"
for dir in /opt/homebrew/opt/openssl@3/bin /usr/local/opt/openssl@3/bin; do
    [ -d "$dir" ] && PATH="$dir:$PATH"
done
WORK="$(mktemp -d)/update test"
APPS="$WORK/Applications"
DATA="$WORK/data"
RELEASE="$WORK/release"
mkdir -p "$APPS" "$DATA" "$RELEASE"

fail() {
    echo "FAIL: $*" >&2
    exit 1
}
version_of() { /usr/libexec/PlistBuddy -c "Print :CFBundleShortVersionString" "$1/Contents/Info.plist"; }

echo "==> $(basename "$OLD_ZIP") installed in $APPS"
ditto -x -k "$OLD_ZIP" "$APPS"
APP="$(ls -d "$APPS"/*.app)"
OLD_VERSION="$(version_of "$APP")"

echo "==> $(basename "$NEW_ZIP") as a test's release, signed with a throwaway key"
NEW_NAME="$(basename "$NEW_ZIP")"
NEW_VERSION="$(echo "$NEW_NAME" | sed -E 's/^[^-]+-([0-9.]+)-.*/\1/')"
cp "$NEW_ZIP" "$RELEASE/"
(cd "$RELEASE" && sha256sum "$NEW_NAME" > SHA256SUMS)
openssl genpkey -algorithm ed25519 -out "$WORK/key.pem" 2>/dev/null
KEY_HEX="$("$ROOT/tools/release_sign.sh" public-key "$WORK/key.pem")"
RELEASE_PUBLIC_KEY="$KEY_HEX" RELEASE_SIGNING_KEY="$(cat "$WORK/key.pem")" "$ROOT/tools/release_sign.sh" sign "$RELEASE/SHA256SUMS"
URL="file://$(echo "$RELEASE" | sed 's/ /%20/g')" # (a URL's spaces encoded: the folder's name has one)
cat > "$RELEASE/release.json" <<EOF
{"tag_name": "v$NEW_VERSION", "html_url": "$URL", "assets": [
  {"name": "$NEW_NAME", "browser_download_url": "$URL/$NEW_NAME"},
  {"name": "SHA256SUMS", "browser_download_url": "$URL/SHA256SUMS"},
  {"name": "SHA256SUMS.sig", "browser_download_url": "$URL/SHA256SUMS.sig"}]}
EOF
printf '{"tag": "v%s"}\n' "$NEW_VERSION" > "$DATA/update-request.json"

echo "==> $OLD_VERSION's launcher started, asked to update to $NEW_VERSION"
KF4_DATA_DIR="$DATA" KF4_UPDATE_URL="$URL/release.json" KF4_UPDATE_KEY="$KEY_HEX" KF4_UPDATE_CHECK=0 \
    "$APP/Contents/MacOS/holyland" --launcher > "$WORK/old.log" 2>&1 &
OLD_PID=$!
# the old launcher exits once the new one has started; the new one (a session of its own) shows its window
for _ in $(seq 1 120); do
    kill -0 "$OLD_PID" 2>/dev/null || break
    sleep 1
done
kill -0 "$OLD_PID" 2>/dev/null && { kill "$OLD_PID"; tail -20 "$WORK/old.log"; fail "the old launcher did not finish the update"; }
[ "$(version_of "$APP")" = "$NEW_VERSION" ] || { tail -20 "$WORK/old.log"; fail "$APP is $(version_of "$APP"), not $NEW_VERSION"; }
echo "ok: $APP is $NEW_VERSION"
(cd "$APP/Contents/Resources/content" && sha256sum --check --quiet --strict manifest.txt) ||
    fail "the new app's files are not its release's (above)"
echo "ok: every file of the new app's manifest"
sleep 3 # (the new launcher's start removes what the update left)
NEW_PIDS="$(pgrep -f "$APP/Contents/MacOS/holyland" || true)"
[ -n "$NEW_PIDS" ] || fail "the new launcher is not running"
echo "ok: the new launcher started"
kill $NEW_PIDS 2>/dev/null || true
LEFT="$(ls -a "$APPS" | grep -v -E '^(\.|\.\.|.*\.app)$' || true)"
[ -z "$LEFT" ] || fail "left beside the app: $LEFT"
echo "ok: nothing left beside the app"
echo "update test passed: $OLD_VERSION -> $NEW_VERSION ($WORK)"
