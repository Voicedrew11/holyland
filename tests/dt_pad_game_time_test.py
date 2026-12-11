#!/usr/bin/env python3
"""tools/dt_pad_game_time.py on a made-up script and hash log: lines before the start stay in vblanks, lines after
become the passes that began in their vblanks, look and event lines stay, a vblank span with no pass is commented"""
import os
import subprocess
import sys
import tempfile

TOOL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools", "dt_pad_game_time.py")
# passes 1.. begin every second vblank from 100
HASHES = "".join("%d %d ram=0 spr=0 data=0 bss=0\n" % (p, 98 + 2 * p) for p in range(1, 200))
SCRIPT = """# test
50 START 4
110 ly=0 10      # walk
120 CROSS        # six vblanks by default
130 look 0x1p+0 0x0p+0
131 CROSS 1
"""
WANT = [
    "50 START 4",
    "g6 ly=0 5",       # vblanks 110..119: passes 6..10 began at 110, 112, ..., 118
    "g11 CROSS 3",     # 120..125: passes 11, 12, 13
    "130 look 0x1p+0 0x0p+0",
    "# (vblank 131 for 1: no pass began in it)",
]

with tempfile.TemporaryDirectory() as d:
    open(os.path.join(d, "h"), "w").write(HASHES)
    open(os.path.join(d, "s"), "w").write(SCRIPT)
    out = subprocess.run([sys.executable, TOOL, os.path.join(d, "s"), os.path.join(d, "h"), "100"],
                         capture_output=True, text=True, check=True).stdout
got = [line.split("    #")[0].split("   #")[0].strip() for line in out.splitlines()[2:]]
got = [g if not g.startswith("# (") else g.split(")")[0] + ")" for g in got]
failed = 0
for want in WANT:
    if not any(g.startswith(want) for g in got):
        print("FAIL: no line %r in:\n%s" % (want, out))
        failed += 1
print("dt_pad_game_time: %d of %d failed" % (failed, len(WANT)))
sys.exit(1 if failed else 0)
