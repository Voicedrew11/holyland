#!/usr/bin/env python3
"""The delta-time rules, checked over the game's code as the build compiles it and over the ledger
(docs/plans/delta-time.md 2.3 and V0). Exit status 1 on any finding.

    tools/dt_lint.py [--build out/linux-clang] [--ledger docs/plans/delta-time-ledger.tsv]

The ledger:
  L1  every row is well formed: a known kind and status; `not-frame-tied` gives its reason; a `tested` row names
      the scenario that runs it.
  L2  the ledger is current: every site the census finds in the code has its row (run tools/dt_census.py).
The code:
  L3  a function with a converted site steps no ledger site by hand: each of its sites goes through a gt_ helper.
  L4  no clock is read in the game's code: dt comes only from the port's pacing or a replay's list.
  L5  randomness: a reviewed `chance` row says which it is (`chance-event`: one draw per event, kept; `chance-pass`:
      a draw each pass while something holds, drawn once as a wait); a converted `chance-pass` site draws with
      gt_wait_chance.
"""
import argparse
import collections
import json
import multiprocessing
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dt_census  # noqa: E402  (the same compiler pass and the ledger's reader)

KINDS = {"motion", "accelerated", "decay", "approach", "turning", "timer", "periodic", "chance", "chance-event",
         "chance-pass", "threshold", "animation", "hits", "not-frame-tied", "review"}
STATUSES = ("proposed", "reviewed", "converted", "tested")
CONVERTED = ("converted", "tested")
HOST_CLOCKS = {"clock_gettime", "gettimeofday", "time", "clock", "SDL_GetTicks", "SDL_GetTicksNS",
               "SDL_GetPerformanceCounter", "QueryPerformanceCounter", "GetTickCount", "GetTickCount64",
               "timeGetTime", "mach_absolute_time", "port_host_time_ns", "port_clock_now_ns"}


def lint_ledger(rows, findings):
    for i, r in enumerate(rows, 2):
        where = "%s:%s (ledger line %d)" % (r["file"], r["line"], i)
        status = r.get("status", "")
        if status.startswith("not-frame-tied"):
            if not status[len("not-frame-tied"):].strip(" :"):
                findings.append(("L1", where, "not-frame-tied without its reason"))
            continue
        if status not in STATUSES:
            findings.append(("L1", where, "unknown status %r" % status))
        if r.get("kind") not in KINDS:
            findings.append(("L1", where, "unknown kind %r" % r.get("kind")))
        if status == "tested" and not r.get("scenario"):
            findings.append(("L1", where, "tested, but no scenario named"))
        if status != "proposed" and r.get("kind") == "chance":
            findings.append(("L5", where, "reviewed chance: say chance-event or chance-pass"))
        if status != "proposed" and r.get("kind") == "review":
            findings.append(("L1", where, "reviewed, but still kind `review`"))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--build", default="out/linux-clang")
    p.add_argument("--ledger", default="docs/plans/delta-time-ledger.tsv")
    p.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 2))
    a = p.parse_args()

    rows = dt_census.read_ledger(a.ledger)
    if not rows:
        sys.exit("dt_lint: no ledger at %s (run tools/dt_census.py)" % a.ledger)
    findings = []
    lint_ledger(rows, findings)

    commands = json.load(open(os.path.join(a.build, "compile_commands.json")))
    src_root = os.path.realpath(os.path.join(a.build, "decomp_src", "src"))
    entries = [e for e in commands if os.path.realpath(e["file"]).startswith(src_root + os.sep)]
    with multiprocessing.Pool(a.jobs) as pool:
        results = pool.map(dt_census.census_of, entries, chunksize=1)

    in_ledger = collections.Counter((r["file"], r["function"], " ".join(r["code"].split())) for r in rows)
    converted_functions = {(r["file"], r["function"]) for r in rows if r.get("status") in CONVERTED}
    chance_pass_lines = {(r["file"], r["function"], " ".join(r["code"].split())) for r in rows
                         if r.get("kind") == "chance-pass" and r.get("status") in CONVERTED}
    for r in results:
        if "error" in r:
            findings.append(("--", r["path"], "clang failed: " + r["error"][:300]))
            continue
        rel = os.path.relpath(r["path"], src_root)
        names = {f[0]: f[1] for f in r["functions"]}
        lines = r["lines"]
        for s in r["sites"]:
            fn = names.get(s["function"], s["function"])
            code = lines[s["line"] - 1].strip() if 0 < s["line"] <= len(lines) else ""
            key = (rel, fn, " ".join(code.split()))
            where = "%s:%d %s" % (rel, s["line"], fn)
            if s["category"] != "compare" and in_ledger[key] == 0:
                findings.append(("L2", where, "not in the ledger: %s" % code))
            if (rel, fn) in converted_functions and s["category"] in ("step", "self", "scale", "clock") \
                    and "gt_" not in code:
                findings.append(("L3", where, "a converted function steps by hand: %s" % code))
            if s["category"] == "rand" and key in chance_pass_lines and "gt_wait_chance" not in code:
                findings.append(("L5", where, "a converted chance-pass draws without gt_wait_chance"))
        for caller, callee, how in r["calls"]:
            if how == "call" and callee in HOST_CLOCKS:
                findings.append(("L4", "%s %s" % (rel, names.get(caller, caller)), "reads a clock: %s()" % callee))

    by_rule = collections.Counter(f[0] for f in findings)
    for rule, where, what in findings[:200]:
        print("%s  %s: %s" % (rule, where, what))
    if len(findings) > 200:
        print("... and %d more" % (len(findings) - 200))
    print("dt_lint: %d findings%s" % (len(findings),
                                      " (" + ", ".join("%s %d" % kv for kv in sorted(by_rule.items())) + ")"
                                      if findings else ""))
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
