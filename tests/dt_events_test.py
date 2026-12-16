#!/usr/bin/env python3
"""tools/dt_events.py on small logs: the same log agrees, a moved event is caught past the tolerance and passes
within it, and a lost or gained event always fails"""
import os
import subprocess
import sys
import tempfile

TOOL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools", "dt_events.py")

BASE = """10 hit_entity e=41b23260:56 scale=1
10 state e=41b23260:56 from=1 to=2
12 death e=41b23260:56
12 item_drop e=41b23260:56 result=1
"""


def run(a, b, *args):
    with tempfile.TemporaryDirectory() as d:
        pa, pb = os.path.join(d, "a"), os.path.join(d, "b")
        open(pa, "w").write(a)
        open(pb, "w").write(b)
        return subprocess.run([sys.executable, TOOL, pa, pb] + list(args), capture_output=True, text=True)


def expect(name, result, code):
    if result.returncode != code:
        print("FAIL %s: exit %d, want %d\n%s" % (name, result.returncode, code, result.stdout + result.stderr))
        return 1
    return 0


failed = 0
failed += expect("same", run(BASE, BASE), 0)
moved = BASE.replace("12 death", "13.5 death")
failed += expect("moved, no tolerance", run(BASE, moved), 1)
failed += expect("moved, within 2 passes", run(BASE, moved, "--tolerance", "2"), 0)
lost = BASE.replace("12 death e=41b23260:56\n", "")
failed += expect("lost", run(BASE, lost, "--tolerance", "100"), 1)
gained = BASE + "20 hit_entity e=41b23260:56 scale=1\n"
failed += expect("gained", run(BASE, gained, "--tolerance", "100"), 1)
other_result = BASE.replace("result=1", "result=0")
failed += expect("field differs", run(BASE, other_result), 1)
failed += expect("field ignored", run(BASE, other_result, "--ignore-fields", "result"), 0)
print("dt_events: %d failed" % failed)
sys.exit(1 if failed else 0)
