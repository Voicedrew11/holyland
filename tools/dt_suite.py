#!/usr/bin/env python3
"""The delta-time work's suite (docs/plans/delta-time.md, V1 to V4): every pad script in tests/ and the scenarios of
tools/layer_inventory.py (the title, menus, maps, water, combat, spells, map changes, saving ...), each played headless
with a fixed clock, so that a run repeats exactly: 55 runs. Left out, as no two of their runs are alike: the cinematic
camera's script and the mouse spins (KF4_DIAG_SPIN), which step by the wall clock.

    tools/dt_suite.py record --exe EXE --out DIR [--disc ISO] [--only NAME,...] [--jobs N]
    tools/dt_suite.py check  --exe EXE --reference DIR --out DIR [--disc ISO] [--only NAME,...] [--jobs N]
    tools/dt_suite.py list

record: each run's state hashes (KF4_STATE_HASH) and event log (KF4_EVENT_LOG) into DIR/NAME/, and DIR/suite.json
(the program's hash, each run's exit and counts). With a coverage build (-DKF4_COVERAGE=ON) each run also leaves
DIR/NAME/coverage.profraw, for tools/dt_coverage.py.

check: the suite played again, each run compared with the reference's: the event logs must be the same
(tools/dt_events.py, no tolerance), and, when both are the same program, the state hashes too, pass for pass. A
check by another build compares events only: its memory, against the reference build's, is tools/dt_compare_builds.py's.

DIR holds what the game did with the disc's data: keep it out of the repository (out/ is ignored).
"""
import argparse
import concurrent.futures
import hashlib
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import layer_inventory as inv  # noqa: E402
import map_tour  # noqa: E402

CLOCK = "2001-06-01T12:00:00"
EXTRA_VBLANKS = 300  # played past a pad script's last line, so that what it set off happens

# the pad scripts of tests/: (name, script, options, environment); frames from the script's last line unless given.
# Not tests/cinematic.pad: the cinematic camera steps by the wall clock (game/cinematic.c), so no two runs are alike
PAD_RUNS = [
    ("pad newgame 009", "tests/newgame.pad", ["--teleport", "1900:9:2", "--invincible", "--frames", "6000"], {}),
    ("pad walk", "tests/walk.pad", ["--frames", "4200"], {}),
    ("pad walk game time", "tests/walk_game_time.pad", ["--frames", "4200"], {}),
    ("pad herb", "tests/herb.pad", ["--frames", "1881"], {}),
    ("pad twin stick", "tests/twin_stick.pad", ["--frames", "3000"], {"KF4_TWIN_STICK_SCRIPTED": "1"}),
    ("pad stick actions", "tests/stick_actions.pad", [], {}),
]


def slug(name):
    return name.replace(" ", "_")


def last_vblank(script):
    """the last vblank a pad script's vblank lines reach"""
    end = 0
    for line in open(os.path.join(ROOT, script)):
        words = line.split("#")[0].split()
        if not words or words[0].startswith("g"):
            continue
        held = int(words[-1], 0) if len(words) >= 3 and words[-1].isdigit() else 6
        end = max(end, int(words[0], 0) + held)
    return end


def runs(a):
    """every run of the suite: {name: (command after the program, environment, folder setup)}"""
    out = {}
    for name, script, options, env in PAD_RUNS:
        opts = list(options)
        if "--frames" not in opts:
            opts += ["--frames", str(last_vblank(script) + EXTRA_VBLANKS)]
        out[name] = {"input": os.path.join(ROOT, script), "options": opts, "env": env, "scenario": None}
    for name in inv.SCENARIOS:
        if "KF4_DIAG_SPIN" in inv.scenario(name)["env"]:
            continue  # (the spins turn by the wall clock, port/sdk/controls.c: no two runs are alike)
        out["scenario " + name] = {"scenario": name}
    return out


def command(a, name, run, folder):
    frames_args = []
    env = {}
    if run["scenario"] is None:
        cmd = ["--input", run["input"]] + run["options"]
        env.update(run["env"])
    else:
        sc = inv.scenario(run["scenario"])
        pad = os.path.join(folder, "input.pad")
        inv.write_pad(pad, sc, None)
        cmd = ["--input", pad, "--frames", str(inv.last_vblank(sc))] + inv.game_args(a, sc, folder)
        if sc["fx"]:
            env["KF4_FX"] = sc["fx"]
        env.update(sc["env"])
    frames = int(cmd[cmd.index("--frames") + 1])
    # (headless draws only when pictures are asked for: one near the end, so that the game runs as it does in play)
    frames_args = ["--dump-frames", str(max(1, frames - 10)), "--dump-dir", os.path.join(folder, "pictures")]
    return ([a.exe, "--disc", a.disc, "--headless", "--no-audio", "--saves", "none", "--clock", CLOCK] + cmd +
            frames_args), env


def play(a, name, run):
    folder = os.path.join(a.out, slug(name))
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(os.path.join(folder, "data"))
    os.makedirs(os.path.join(folder, "pictures"))
    cmd, env_extra = command(a, name, run, folder)
    env = dict(os.environ)
    env.pop("KF4_FX", None)
    env.update(env_extra)
    env.update({"KF4_DATA_DIR": os.path.join(folder, "data"), "KF4_STATE_HASH": os.path.join(folder, "hashes.txt"),
                "KF4_EVENT_LOG": os.path.join(folder, "events.txt"),
                "LLVM_PROFILE_FILE": os.path.join(folder, "coverage.profraw")})
    with open(os.path.join(folder, "log.txt"), "w") as log:
        try:
            r = subprocess.run(cmd, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=1800)
            code = r.returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
    shutil.rmtree(os.path.join(folder, "data"), ignore_errors=True)
    shutil.rmtree(os.path.join(folder, "pictures"), ignore_errors=True)
    count = lambda f: sum(1 for _ in open(f)) if os.path.exists(f) else 0  # noqa: E731
    return {"exit": code, "passes": count(os.path.join(folder, "hashes.txt")),
            "events": count(os.path.join(folder, "events.txt"))}


def program_hash(exe):
    h = hashlib.sha256()
    with open(exe, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def play_all(a, selected):
    a.disc_files = map_tour.Disc(a.disc)
    a.base = None  # (the scenarios start with a New Game: no made-up save)
    os.makedirs(a.out, exist_ok=True)
    results = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
        futures = {pool.submit(play, a, name, run): name for name, run in selected.items()}
        for f in concurrent.futures.as_completed(futures):
            name = futures[f]
            results[name] = f.result()
            r = results[name]
            print("  %-34s exit %-7s %6d passes %7d events" % (name, r["exit"], r["passes"], r["events"]), flush=True)
    suite = {"exe": os.path.abspath(a.exe), "program": program_hash(a.exe), "clock": CLOCK,
             "runs": {k: results[k] for k in sorted(results)}}
    with open(os.path.join(a.out, "suite.json"), "w") as f:
        json.dump(suite, f, indent=1)
    return suite


def compare(a, suite, reference):
    same_program = suite["program"] == reference["program"]
    print("\nagainst %s (%s program)" % (a.reference, "the same" if same_program else "another"))
    failed = 0
    for name in sorted(suite["runs"]):
        mine = os.path.join(a.out, slug(name))
        theirs = os.path.join(a.reference, slug(name))
        if name not in reference["runs"]:
            print("  %-34s not in the reference" % name)
            continue
        problems = []
        if suite["runs"][name]["exit"] != 0:
            problems.append("exit %s" % suite["runs"][name]["exit"])
        r = subprocess.run([sys.executable, os.path.join(HERE, "dt_events.py"), os.path.join(theirs, "events.txt"),
                            os.path.join(mine, "events.txt")], capture_output=True, text=True)
        if r.returncode != 0:
            problems.append("events differ")
        if same_program:
            ha = open(os.path.join(theirs, "hashes.txt")).read().splitlines()
            hb = open(os.path.join(mine, "hashes.txt")).read().splitlines()
            first = next((i for i, (x, y) in enumerate(zip(ha, hb)) if x != y), None)
            if first is not None:
                problems.append("hashes differ from pass %s" % ha[first].split()[0])
            elif len(ha) != len(hb):
                problems.append("%d passes, the reference %d" % (len(hb), len(ha)))
        failed += bool(problems)
        print("  %-34s %s" % (name, "; ".join(problems) if problems else "same"))
    print("\n%d of %d runs differ" % (failed, len(suite["runs"])))
    return 1 if failed else 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("mode", choices=["record", "check", "list"])
    p.add_argument("--exe", default=os.path.join(ROOT, "out", "linux-clang", "kf4"))
    p.add_argument("--disc", default=os.environ.get("KF4_DISC", ""))
    p.add_argument("--out")
    p.add_argument("--reference")
    p.add_argument("--only", default="")
    p.add_argument("--jobs", type=int, default=4)
    a = p.parse_args()
    all_runs = runs(a)
    if a.mode == "list":
        for name in all_runs:
            print(name)
        return 0
    if not a.disc or not a.out:
        sys.exit("dt_suite: give --disc (or KF4_DISC) and --out")
    a.out = os.path.abspath(a.out)
    a.exe = os.path.abspath(a.exe)
    wanted = [x.strip() for x in a.only.split(",") if x.strip()]
    selected = {k: v for k, v in all_runs.items() if not wanted or k in wanted}
    if wanted and len(selected) != len(wanted):
        sys.exit("dt_suite: no run called %s (tools/dt_suite.py list)" % ", ".join(set(wanted) - set(selected)))
    if a.mode == "check" and not a.reference:
        sys.exit("dt_suite: check wants --reference DIR")
    print("playing %d runs with %s" % (len(selected), a.exe))
    suite = play_all(a, selected)
    if a.mode == "record":
        bad = [k for k, v in suite["runs"].items() if v["exit"] != 0]  # (0 passes is right for the title's runs)
        print("\nrecorded %d runs in %s%s" % (len(suite["runs"]), a.out,
                                             ("; not played through: " + ", ".join(bad)) if bad else ""))
        return 1 if bad else 0
    return compare(a, suite, json.load(open(os.path.join(a.reference, "suite.json"))))


if __name__ == "__main__":
    sys.exit(main())
