#!/bin/bash
# The speed test on macOS, to watch: the game plays tests/newgame.pad by itself, is taken to map 0 at vblank 1900
# (about 35 seconds in), and keeps going there for about a minute more, with the FPS counter on. Your own picture
# settings, from a copy of your data folder (out/demo-data), so your saves and settings are never written; the frame
# rate always the screen's own (Monitor) with vsync.
# At the end it prints what the window showed. Extra arguments go to the game (e.g. --frames 9000 for longer).
set -euo pipefail
cd "$(dirname "$0")"

GAME=out/macos-clang-release/kf4
DISC="${KF4_DISC:-out/disc/kf4.iso}"
DATA=out/demo-data
# (your data folder: Application Support since 2026-12-03, before that Linux's place)
OWN="$HOME/Library/Application Support/Holyland"
[ -d "$OWN" ] || OWN="$HOME/.local/share/holyland"

[ -x "$GAME" ] || { echo "No build at $GAME (cmake --build out/macos-clang-release)." >&2; exit 1; }
[ -e "$DISC" ] || { echo "No disc image at $DISC (set KF4_DISC=/path/to/kf4.iso)." >&2; exit 1; }
mkdir -p "$DATA"
# (your settings, and your pipeline cache the first time, so that it does not build every shader again)
[ -f "$OWN/settings.json" ] && cp "$OWN/settings.json" "$DATA/"
# (always the screen's own rate with vsync, whatever yours say, so that runs compare: 60 on this Mac's screen)
[ -f "$DATA/settings.json" ] && sed -i '' -e 's/"frame_rate":[^,]*,/"frame_rate":	"monitor",/' \
    -e 's/"vsync":[^,]*,/"vsync":	true,/' -e 's/"tearing":[^,]*,/"tearing":	false,/' "$DATA/settings.json"
[ -f "$DATA/pc_pipelines.bin" ] || { [ -f "$OWN/pc_pipelines.bin" ] && cp "$OWN/pc_pipelines.bin" "$DATA/"; } || true

LOG="$DATA/last-run.log"
echo "Running... (the window opens; it walks and teleports by itself; it closes on its own after about 100 seconds)"
KF4_READ_SETTINGS=1 KF4_DATA_DIR="$DATA" "$GAME" --disc "$DISC" --input tests/newgame.pad --teleport 1900:0:0 \
    --invincible --no-audio --saves none --show-fps --stats --frames 6000 "$@" > "$LOG" 2>&1 || true

echo
echo "What the window showed (whole run, including the start before map 0):"
grep -o 'vblanks showed a new one (1, 2, 3+ vblanks after the last: [0-9, ]*)' "$LOG" | sed 's/^/  /' || true
grep -o '[0-9]* the last again' "$LOG" | sed 's/^/  vblanks that showed the picture before again: /' || true
grep -o 'pictures between drawn ([0-9]*' "$LOG" | head -1 | sed 's/ (/: /; s/^/  /' || true
grep -o "the vblank's scene alone [0-9.]*" "$LOG" | sed 's/$/ ms of GPU time (budget estimate)/; s/^/  /' || true
echo "  (gaps of 1 vblank are 60 pictures a second, 2 are 30; the whole log: $LOG)"
