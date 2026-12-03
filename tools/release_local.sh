#!/usr/bin/env bash
# A release made on this computer, not on GitHub's runners (docs/port/LAUNCHER.md, "Making a release"): tags HEAD
# vX.Y.Z, builds the AppImage (in an Ubuntu 22.04 container, packaging/linux/Containerfile), the Windows zip
# (llvm-mingw cross-compiling the launcher) and installer (Inno Setup in Wine), builds the game from the AppImage as a
# player's launcher does, makes and checks the deltas from the last releases, signs SHA256SUMS, then pushes the tag
# and opens a DRAFT release with the files. Publishing the draft is what players' launchers see.
#
# The macOS app's zip needs a Mac: GitHub's makes it (release.yml's macos job, started here with its `version` input
# as the builds begin, and checked there with a player's build), and it is downloaded before SHA256SUMS is signed.
# MACOS_ZIP=<the zip> uses one made elsewhere instead (packaging/macos/build-macos.sh on a Mac, at HEAD, as X.Y.Z).
# With --no-upload and no MACOS_ZIP the release has no macOS zip.
#
#   tools/release_local.sh X.Y.Z             everything, up to the draft
#   tools/release_local.sh X.Y.Z --no-upload stops before pushing anything (the files are in out/release-X.Y.Z/dist)
#
# Run again after a failure: a tag already at HEAD is kept, and the Linux tools are cached (out/toolchain-linux-*).
#
# Needs: podman; wine with Inno Setup at $ISCC_EXE (default ~/.wine/drive_c/InnoSetup/ISCC.exe); llvm-mingw's Linux
# build at $LLVM_MINGW (default the one in out/llvm-mingw-linux/); gh, logged in; the release key at
# $RELEASE_SIGNING_KEY_FILE (default ~/.config/holyland-release/release-signing-key.pem) or in $RELEASE_SIGNING_KEY.
#
# Not done here, unlike GitHub's Windows runner: a player's build from the Windows packages and the installer's
# update over the last release (packaging/windows/update_test.sh): both need Windows itself.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
NEW="${1:-}"
UPLOAD=1
[ "${2:-}" = "--no-upload" ] && UPLOAD=0
[ -n "$NEW" ] || { echo "usage: tools/release_local.sh MAJOR.MINOR.PATCH [--no-upload]"; exit 1; }
# shellcheck disable=SC1091
. packaging/package.env

say() { echo; echo "==> $*"; }
fail() { echo "release_local.sh: $*" >&2; exit 1; }

ISCC_EXE="${ISCC_EXE:-$HOME/.wine/drive_c/InnoSetup/ISCC.exe}"
LLVM_MINGW="${LLVM_MINGW:-$(ls -d "$ROOT"/out/llvm-mingw-linux/llvm-mingw-*-x86_64 2>/dev/null | tail -1)}"
KEY_FILE="${RELEASE_SIGNING_KEY_FILE:-$HOME/.config/holyland-release/release-signing-key.pem}"
REPO="$(gh repo view --json nameWithOwner -q .nameWithOwner)"

say "checks"
command -v podman >/dev/null || fail "no podman"
command -v wine >/dev/null && [ -f "$ISCC_EXE" ] || fail "no Inno Setup in Wine at $ISCC_EXE"
[ -n "$LLVM_MINGW" ] && [ -x "$LLVM_MINGW/bin/x86_64-w64-mingw32-clang" ] || fail "no llvm-mingw (set LLVM_MINGW)"
HAVE_KEY=1
[ -n "${RELEASE_SIGNING_KEY:-}" ] || [ -f "$KEY_FILE" ] || HAVE_KEY=0
[ "$HAVE_KEY" = 1 ] || [ "$UPLOAD" = 0 ] || fail "no release key at $KEY_FILE"
[ -z "$(git status --porcelain --untracked-files=no --ignore-submodules=dirty)" ] || fail "the working tree has changes"
git submodule status | grep -q '^[-+]' &&
    fail "the submodules are not at their commits: git submodule update --init --recursive"
if [ "$UPLOAD" = 1 ]; then
    branch="$(git rev-parse --abbrev-ref HEAD)"
    git fetch -q origin "$branch"
    [ "$(git rev-parse HEAD)" = "$(git rev-parse "origin/$branch")" ] ||
        fail "HEAD is not origin/$branch: push it first (the release's tag must be on GitHub's history)"
    # CI's Windows job builds and starts the Windows game, which this script does not (v0.3.0 did not start there):
    # its run on HEAD must have passed. HOLYLAND_SKIP_CI=1 releases anyway, for an emergency.
    if [ "${HOLYLAND_SKIP_CI:-0}" != 1 ]; then
        ci="$(gh run list --repo "$REPO" --workflow ci.yml --commit "$(git rev-parse HEAD)" --limit 1 \
            --json status,conclusion -q '.[0] | "\(.status) \(.conclusion)"' || true)"
        [ "$ci" = "completed success" ] ||
            fail "CI on HEAD has not passed (${ci:-no run}): wait for it, or HOLYLAND_SKIP_CI=1 to release anyway"
    fi
fi

# the macOS zip, started now on GitHub's Mac (it takes about as long as the builds here)
MACOS_RUN=""
if [ -n "${MACOS_ZIP:-}" ]; then
    [ "$(basename "$MACOS_ZIP")" = "$NAME-$NEW-macos-arm64.zip" ] || fail "MACOS_ZIP is not $NAME-$NEW-macos-arm64.zip"
elif [ "$UPLOAD" = 1 ]; then
    say "the macOS zip, asked of GitHub's Mac"
    since="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    gh workflow run release.yml --repo "$REPO" --ref "$branch" -f version="$NEW"
    for _ in $(seq 1 30); do
        MACOS_RUN="$(gh run list --repo "$REPO" --workflow release.yml --event workflow_dispatch --branch "$branch" \
            --limit 10 --json databaseId,headSha,createdAt \
            -q ".[] | select(.headSha == \"$(git rev-parse HEAD)\" and .createdAt >= \"$since\") | .databaseId" | head -1)"
        [ -n "$MACOS_RUN" ] && break
        sleep 5
    done
    [ -n "$MACOS_RUN" ] || fail "release.yml's run for the macOS zip did not start"
    echo "$(gh run view "$MACOS_RUN" --repo "$REPO" --json url -q .url)"
fi

if [ "$(git rev-parse -q --verify "refs/tags/v$NEW^{commit}" || true)" = "$(git rev-parse HEAD)" ]; then
    echo "v$NEW is already HEAD's tag: kept"
else
    tools/release.sh "$NEW"
fi
export HOLYLAND_VERSION="$NEW"
WORK="$ROOT/out/release-$NEW"
DIST="$WORK/dist"
# (a run before left the AppDir's content read-only, as a release's is)
[ -d "$WORK" ] && chmod -R u+w "$WORK"
rm -rf "$ROOT/out/release-$NEW"
mkdir -p "$DIST"

say "the AppImage, on Ubuntu 22.04"
podman build -q -t holyland-release-linux -f packaging/linux/Containerfile packaging/linux >/dev/null
tools_id="$(cat packaging/toolchain.lock packaging/fetch.sh packaging/linux/toolchain.sh packaging/linux/build-sdl3.sh \
    packaging/linux/libxml2-stub/* | sha256sum | cut -c1-16)"
# (label=disable: the tree is not relabelled for the container; keep-id: what it writes is the owner's)
podman run --rm --userns=keep-id --security-opt label=disable -v "$ROOT:$ROOT" -w "$ROOT" \
    -e HOME="$WORK/home" -e HOLYLAND_VERSION -e OUT="$WORK/linux" -e APPIMAGE_EXTRACT_AND_RUN=1 \
    -e HOLYLAND_TOOLCHAIN_CACHE="$ROOT/out/toolchain-linux-$tools_id" \
    holyland-release-linux bash -c 'mkdir -p "$HOME" && git config --global --add safe.directory "*" &&
        packaging/linux/build-appimage.sh'
APPIMAGE="$DIST/$NAME-$NEW-x86_64.AppImage"
cp "$WORK/linux/$NAME-$NEW-x86_64.AppImage" "$APPIMAGE" || fail "no AppImage made"

say "a player's build from it"
PLAYER="$WORK/player"
KF4_DATA_DIR="$PLAYER" "$APPIMAGE" --build-only || { tail -n 60 "$PLAYER/build.log"; fail "the player's build failed"; }
kf4="$(ls "$PLAYER"/builds/*/kf4)"
newest="$(objdump -T "$kf4" "$(dirname "$kf4")/libSDL3.so.0" | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -1)"
echo "the game needs $newest"
[ "$(printf '%s\nGLIBC_2.35\n' "$newest" | sort -V | tail -1)" = GLIBC_2.35 ] || fail "the game needs more than GLIBC_2.35"

say "the Windows zip and installer"
# build-windows.sh names Windows paths with cygpath and runs iscc: Wine's own stand-ins for them
SHIMS="$WORK/shims"
mkdir -p "$SHIMS"
cat > "$SHIMS/cygpath" <<'SH'
#!/bin/sh
[ "$1" = -w ] || exit 1
WINEDEBUG=-all exec winepath -w "$2"
SH
cat > "$SHIMS/iscc" <<SH
#!/bin/sh
WINEDEBUG=-all exec wine "$ISCC_EXE" "\$@"
SH
chmod +x "$SHIMS/cygpath" "$SHIMS/iscc"
PATH="$SHIMS:$PATH" OUT="$WORK/windows" LLVM_MINGW="$LLVM_MINGW" packaging/windows/build-windows.sh
cp "$WORK/windows/$NAME-$NEW-win-x64.zip" "$DIST/" || fail "no Windows zip made"
cp "$WORK/windows/$NAME-$NEW-win-x64-setup.exe" "$DIST/" || fail "no Windows installer made"

say "the macOS zip"
if [ -n "${MACOS_ZIP:-}" ]; then
    cp "$MACOS_ZIP" "$DIST/"
elif [ -n "$MACOS_RUN" ]; then
    gh run watch "$MACOS_RUN" --repo "$REPO" --exit-status --interval 30 >/dev/null ||
        fail "the macOS zip's run failed: $(gh run view "$MACOS_RUN" --repo "$REPO" --json url -q .url)"
    gh run download "$MACOS_RUN" --repo "$REPO" -n macos -D "$WORK/macos"
    cp "$WORK/macos/$NAME-$NEW-macos-arm64.zip" "$DIST/" || fail "the run made no $NAME-$NEW-macos-arm64.zip"
else
    echo "none: --no-upload without MACOS_ZIP"
fi

say "deltas from the last releases"
cmake -S launcher -B out/delta-check -G Ninja -DLAUNCHER_WINDOW=OFF -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build out/delta-check >/dev/null
ctest --test-dir out/delta-check --output-on-failure >/dev/null || fail "the launcher's tests failed"
gh release list --repo "$REPO" --exclude-drafts --exclude-pre-releases --limit 20 --json tagName -q '.[].tagName' |
    awk -v this="v$NEW" '$0 != this && /^v[0-9]/ && n < 3 { print; n++ }' |
    while read -r tag; do
        old="$WORK/old/$tag"
        mkdir -p "$old"
        gh release download "$tag" --repo "$REPO" -D "$old" -p '*-x86_64.AppImage' -p '*-win-x64.zip' ||
            { echo "$tag: no files to make deltas from"; continue; }
        packaging/make_deltas.sh "$DIST" "$old" "${tag#v}"
        packaging/check_deltas.sh "$DIST" "$old" "${tag#v}" out/delta-check/launcher_delta_check
        rm -rf "$old"
    done

say "checksums, signed"
(cd "$DIST" && sha256sum -- * > SHA256SUMS)
cat "$DIST/SHA256SUMS"
if [ "$HAVE_KEY" = 1 ]; then
    RELEASE_SIGNING_KEY="${RELEASE_SIGNING_KEY:-$(cat "$KEY_FILE")}" tools/release_sign.sh sign "$DIST/SHA256SUMS"
else
    echo "NOT SIGNED: no release key (allowed with --no-upload only)"
fi
ls -la "$DIST"

if [ "$UPLOAD" = 0 ]; then
    echo "Not uploaded (--no-upload). The files: $DIST"
    exit 0
fi
say "the draft release"
git push -q origin "refs/tags/v$NEW"
gh release create "v$NEW" "$DIST"/* --repo "$REPO" --verify-tag --draft --generate-notes --title "v$NEW"
echo "Draft: $(gh release view "v$NEW" --repo "$REPO" --json url -q .url)"
echo "Check it, then publish it on GitHub (players' launchers see it only then)."
