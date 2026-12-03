#!/bin/bash
# Start King's Field IV (holyland, native arm64 macOS release build).
# Extra arguments go to the game, e.g. ./play-macos.sh --stats
set -euo pipefail
cd "$(dirname "$0")"

GAME=out/macos-clang-release/kf4
DISC="${KF4_DISC:-out/disc/kf4.iso}"

[ -x "$GAME" ] || { echo "No build at $GAME (cmake --preset macos-clang-release && cmake --build out/macos-clang-release)." >&2; exit 1; }
[ -e "$DISC" ] || { echo "No disc image at $DISC (set KF4_DISC=/path/to/kf4.iso)." >&2; exit 1; }

exec "$GAME" --disc "$DISC" "$@"
