#!/bin/bash
# play-macos.sh, logging what the pacing does, to find where and why it drops to 30: each picture's timing (the
# budget's log), how long each present held the game's thread (present.log), the game's messages with the time each
# came, and --stats at the end. Play as usual, then quit the
# game normally (so the stats are written). Logs go to out/play-log/. Extra arguments go to the game.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out/play-log
rm -f out/play-log/budget.log out/play-log/game.log out/play-log/present.log
echo "Logging to out/play-log/ (play, then quit the game normally)"
KF4_SCN_BUDGET_LOG=out/play-log/budget.log KF4_PRESENT_TIME_LOG=out/play-log/present.log ./play-macos.sh --show-fps --stats "$@" 2>&1 |
    perl -MTime::HiRes=time -ne 'BEGIN { $| = 1; $t0 = time } printf "%.3f %s", time - $t0, $_' > out/play-log/game.log
echo "Done: out/play-log/budget.log, present.log and game.log"
