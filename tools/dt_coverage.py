#!/usr/bin/env python3
"""Which of the delta-time ledger's sites the runs executed (docs/plans/delta-time.md V4, "Coverage").

    tools/dt_coverage.py [--build out/linux-clang-cov] [--ledger docs/plans/delta-time-ledger.tsv]
                         [--out report.tsv] RUN.profraw...

The runs are of a coverage build (-DKF4_COVERAGE=ON: CMakeLists.txt), each with LLVM_PROFILE_FILE naming its
.profraw. Their counts are merged (llvm-profdata) and read per line (llvm-cov, the game's files in
BUILD/decomp_src); every ledger row is then executed or not. Printed: how many of each kind and folder ran, and the
rows reached from the play loop that no run executed, which want a scenario. --out writes every row with its count.
"""
import argparse
import collections
import csv
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dt_census  # noqa: E402


def line_counts(build, profraws):
    """{(file under decomp_src/src, line): times run}"""
    src_root = os.path.realpath(os.path.join(build, "decomp_src", "src"))
    with tempfile.TemporaryDirectory() as tmp:
        merged = os.path.join(tmp, "merged.profdata")
        subprocess.run(["llvm-profdata", "merge", "-sparse", "-o", merged] + profraws, check=True)
        lcov = subprocess.run(["llvm-cov", "export", "-format=lcov", "-instr-profile", merged,
                               os.path.join(build, "kf4")], check=True, capture_output=True, text=True).stdout
    counts = {}
    current = None
    for line in lcov.splitlines():
        if line.startswith("SF:"):
            path = os.path.realpath(line[3:])
            current = os.path.relpath(path, src_root) if path.startswith(src_root + os.sep) else None
        elif line.startswith("DA:") and current is not None:
            number, hits = line[3:].split(",")[:2]
            counts[(current, int(number))] = int(hits)
    return counts


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("profraw", nargs="+")
    p.add_argument("--build", default="out/linux-clang-cov")
    p.add_argument("--ledger", default="docs/plans/delta-time-ledger.tsv")
    p.add_argument("--out")
    p.add_argument("--top", type=int, default=40)
    a = p.parse_args()

    counts = line_counts(a.build, a.profraw)
    if not counts:
        sys.exit("dt_coverage: no line of the game's code in the profile (a coverage build's kf4?)")
    rows = dt_census.read_ledger(a.ledger)
    ran = collections.Counter()
    total = collections.Counter()
    missed = []
    for r in rows:
        n = counts.get((r["file"], int(r["line"])), 0)
        r["runs"] = n
        folder = r["file"].split("/")[1] if r["file"].count("/") > 1 else r["file"]
        for key in ("all", "kind " + r["kind"], "folder " + folder, "reached " + r["reached"]):
            total[key] += 1
            ran[key] += 1 if n else 0
        if not n and r["reached"] in ("call", "table", "pointer"):
            missed.append(r)
    print("ledger sites executed: %d of %d" % (ran["all"], total["all"]))
    for prefix in ("reached ", "kind ", "folder "):
        for key in sorted(k for k in total if k.startswith(prefix)):
            print("  %-26s %5d of %5d" % (key, ran[key], total[key]))
    print("\nreached from the play loop but run by no scenario: %d (first %d)" % (len(missed), a.top))
    for r in missed[:a.top]:
        print("  %s:%s %s  %s" % (r["file"], r["line"], r["function"], r["code"][:80]))
    if a.out:
        with open(a.out, "w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=list(rows[0].keys()), delimiter="\t", lineterminator="\n")
            w.writeheader()
            w.writerows(rows)


if __name__ == "__main__":
    main()
