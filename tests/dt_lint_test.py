#!/usr/bin/env python3
"""tools/dt_lint.py's ledger rules (L1, L5) on rows made here: no build needed"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
import dt_lint  # noqa: E402


def row(**kw):
    r = {"file": "game/x.c", "function": "F", "line": "1", "code": "t++;", "kind": "timer", "helper": "gt_timer",
         "status": "proposed", "scenario": ""}
    r.update(kw)
    return r


CASES = [
    ("a proposed row", [row()], []),
    ("unknown kind", [row(kind="wobble")], ["L1"]),
    ("unknown status", [row(status="done")], ["L1"]),
    ("not-frame-tied with no reason", [row(status="not-frame-tied")], ["L1"]),
    ("not-frame-tied with its reason", [row(status="not-frame-tied: a loop over slots")], []),
    ("tested without a scenario", [row(status="tested")], ["L1"]),
    ("tested with its scenario", [row(status="tested", scenario="v4/player-walk")], []),
    ("reviewed chance not decided", [row(kind="chance", status="reviewed")], ["L5"]),
    ("reviewed chance-event", [row(kind="chance-event", status="reviewed")], []),
    ("reviewed but kind review", [row(kind="review", status="reviewed")], ["L1"]),
]

failed = 0
for name, rows, want in CASES:
    findings = []
    dt_lint.lint_ledger(rows, findings)
    got = sorted(f[0] for f in findings)
    if got != sorted(want):
        print("FAIL %s: %s, want %s" % (name, got, want))
        failed += 1
print("dt_lint: %d of %d failed" % (failed, len(CASES)))
sys.exit(1 if failed else 0)
