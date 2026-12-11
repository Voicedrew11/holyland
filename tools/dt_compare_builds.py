#!/usr/bin/env python3
"""Two builds of the game played the same way, compared (docs/plans/delta-time.md V1: a converted build against
today's, in reference mode, must be today's exactly).

    tools/dt_compare_builds.py --exe-a out/ref/kf4 --exe-b out/linux-clang/kf4 --passes 1,300,600,900
                               [--work out/dt_compare] [--keep] -- <the game's options>

Both builds play the game's options as given (headless, with a pad script and --clock, so the runs repeat), with
KF4_EVENT_LOG and KF4_STATE_DUMP at the passes asked for. Then:
- the event logs must be the same (tools/dt_events.py with no tolerance): every hit, death, attack and sound at
  the same pass;
- the game's memory at each pass must be the same, word for word, but for pointers that only moved with the build
  (tools/dt_ramdiff.py --exe-b: a pointer to the same function or global in each build is equal).
The dumps (about 80 MB a pass and a build) are removed once compared, unless --keep. Exit status 0 when all agree.
"""
import argparse
import os
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dt_ramdiff  # noqa: E402

TOOLS = os.path.dirname(os.path.abspath(__file__))


def play(exe, work, name, passes, options):
    folder = os.path.join(work, name)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(os.path.join(folder, "data"))
    env = dict(os.environ)
    env.update({"KF4_STATE_DUMP": ",".join(str(p) for p in passes), "KF4_STATE_DUMP_DIR": folder,
                "KF4_EVENT_LOG": os.path.join(folder, "events.txt"), "KF4_DATA_DIR": os.path.join(folder, "data"),
                "LLVM_PROFILE_FILE": os.path.join(folder, "coverage.profraw")})
    with open(os.path.join(folder, "log.txt"), "w") as log:
        r = subprocess.run([exe] + options, env=env, stdout=log, stderr=subprocess.STDOUT)
    if r.returncode != 0:
        sys.exit("dt_compare_builds: %s ended with %d (%s)" % (exe, r.returncode, os.path.join(folder, "log.txt")))
    missing = [p for p in passes if not os.path.exists(os.path.join(folder, "pass_%d.ram" % p))]
    if missing:
        sys.exit("dt_compare_builds: %s never reached passes %s" % (exe, missing))
    return folder


def main():
    argv = sys.argv[1:]
    options = []
    if "--" in argv:
        options = argv[argv.index("--") + 1:]
        argv = argv[:argv.index("--")]
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--exe-a", required=True)
    p.add_argument("--exe-b", required=True)
    p.add_argument("--passes", required=True, help="the passes to compare memory at, comma-separated")
    p.add_argument("--work", default="out/dt_compare")
    p.add_argument("--keep", action="store_true", help="keep the dumps")
    a = p.parse_args(argv)
    if not options:
        sys.exit("dt_compare_builds: give the game's options after --")
    passes = [int(x) for x in a.passes.split(",") if x]

    folder_a = play(a.exe_a, a.work, "a", passes, options)
    folder_b = play(a.exe_b, a.work, "b", passes, options)
    failed = False

    print("== events")
    r = subprocess.run([sys.executable, os.path.join(TOOLS, "dt_events.py"), os.path.join(folder_a, "events.txt"),
                        os.path.join(folder_b, "events.txt")], capture_output=True, text=True)
    print(r.stdout.rstrip())
    failed = failed or r.returncode != 0

    syms_a = dt_ramdiff.Symbols(a.exe_a)
    syms_b = dt_ramdiff.Symbols(a.exe_b)
    for n in passes:
        print("== memory at pass %d" % n)
        rows, moved = dt_ramdiff.compare(folder_a, n, folder_b, n, syms_a, syms_b, dt_ramdiff.PART_NAMES)
        dt_ramdiff.report(rows, moved, True, top=20)
        failed = failed or bool(rows)
        if not a.keep:
            for part in dt_ramdiff.PART_NAMES:
                for folder in (folder_a, folder_b):
                    os.remove(os.path.join(folder, "pass_%d.%s" % (n, part)))
    print("\n%s" % ("DIFFERENT" if failed else "SAME: events, and memory at passes %s" % a.passes))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
