#!/usr/bin/env python3
"""Two runs' event logs compared (KF4_EVENT_LOG, game/event_log.c; docs/plans/delta-time.md V3).

    tools/dt_events.py A.txt B.txt [--tolerance PASSES] [--ignore-fields result,scale] [--kinds hit_entity,death]
                       [--from PASS] [--to PASS] [--top N]

A line of a log: the game time (passes, maybe with a fraction), the event's kind, then name=value fields.

Events are matched by their kind and fields (`death e=41b23260:56`): the n-th such event of A with the n-th of B.
For each kind it prints how many each run had, how many have no partner, and how far apart in game time the
matched ones are (largest and 95th percentile). The exit status is 0 when every event has a partner and every
pair is within --tolerance passes (0 by default: the same run twice, or a run against its reference, must agree
exactly), 1 otherwise.

A run at another rate should keep every event and move each by under a pass or two; what it may not do is lose
or gain one (a hit not landed, a death, a drop that the other run had). --ignore-fields leaves fields out of the
match (a drop's `result` is random, and with a keyed generator it must agree: leave it in then).
"""
import argparse
import sys
from collections import defaultdict


def read_log(path, ignore, kinds, start, end):
    """{(kind, fields): [game time, ...]} in the log's order"""
    events = defaultdict(list)
    with open(path) as f:
        for n, line in enumerate(f, 1):
            parts = line.split()
            if len(parts) < 2:
                continue
            try:
                t = float(parts[0])
            except ValueError:
                sys.exit("%s:%d: no game time at the line's start" % (path, n))
            if (start is not None and t < start) or (end is not None and t > end):
                continue
            kind = parts[1]
            if kinds and kind not in kinds:
                continue
            fields = tuple(p for p in parts[2:] if p.split("=", 1)[0] not in ignore)
            events[(kind, fields)].append(t)
    return events


def percentile(values, p):
    if not values:
        return 0.0
    s = sorted(values)
    return s[min(len(s) - 1, int(round(p / 100.0 * (len(s) - 1))))]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("a")
    p.add_argument("b")
    p.add_argument("--tolerance", type=float, default=0.0, help="largest drift in passes allowed (default 0)")
    p.add_argument("--ignore-fields", default="", help="fields left out of the match, comma-separated")
    p.add_argument("--kinds", default="", help="only these kinds, comma-separated")
    p.add_argument("--from", dest="start", type=float)
    p.add_argument("--to", dest="end", type=float)
    p.add_argument("--top", type=int, default=12, help="unpartnered events and worst drifts shown per kind")
    a = p.parse_args()

    ignore = set(x for x in a.ignore_fields.split(",") if x)
    kinds = set(x for x in a.kinds.split(",") if x)
    ea = read_log(a.a, ignore, kinds, a.start, a.end)
    eb = read_log(a.b, ignore, kinds, a.start, a.end)

    by_kind = defaultdict(lambda: {"a": 0, "b": 0, "lost": [], "gained": [], "drift": []})
    for key in set(ea) | set(eb):
        kind = key[0]
        ta, tb = ea.get(key, []), eb.get(key, [])
        k = by_kind[kind]
        k["a"] += len(ta)
        k["b"] += len(tb)
        for x, y in zip(ta, tb):
            k["drift"].append((abs(y - x), x, y, key))
        for x in ta[len(tb):]:
            k["lost"].append((x, key))
        for y in tb[len(ta):]:
            k["gained"].append((y, key))

    failed = False
    print("%-18s %8s %8s %6s %6s %9s %9s" % ("kind", "A", "B", "only A", "only B", "drift max", "drift p95"))
    for kind in sorted(by_kind):
        k = by_kind[kind]
        drifts = [d[0] for d in k["drift"]]
        worst = max(drifts) if drifts else 0.0
        bad = k["lost"] or k["gained"] or worst > a.tolerance
        failed = failed or bool(bad)
        print("%-18s %8d %8d %6d %6d %9.3f %9.3f%s" % (kind, k["a"], k["b"], len(k["lost"]), len(k["gained"]), worst,
                                                     percentile(drifts, 95), "  <--" if bad else ""))
    for kind in sorted(by_kind):
        k = by_kind[kind]
        if k["lost"]:
            print("\n%s only in A (%d):" % (kind, len(k["lost"])))
            for t, key in sorted(k["lost"])[:a.top]:
                print("  %10.3f %s" % (t, " ".join(key[1])))
        if k["gained"]:
            print("\n%s only in B (%d):" % (kind, len(k["gained"])))
            for t, key in sorted(k["gained"])[:a.top]:
                print("  %10.3f %s" % (t, " ".join(key[1])))
        over = sorted((d for d in k["drift"] if d[0] > a.tolerance), reverse=True)
        if over:
            print("\n%s moved more than %g passes (%d):" % (kind, a.tolerance, len(over)))
            for d, x, y, key in over[:a.top]:
                print("  %10.3f -> %10.3f %s" % (x, y, " ".join(key[1])))
    print("\n%s" % ("DIFFERENT" if failed else "SAME (within %g passes)" % a.tolerance))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
