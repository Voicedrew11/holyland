#!/usr/bin/env python3
"""A pad script's play in game time (port/sdk/libpad.c: g<pass> lines; docs/plans/delta-time.md V3).

    tools/dt_pad_game_time.py SCRIPT.pad HASHES.txt FROM_VBLANK > SCRIPT_game_time.pad

HASHES.txt is a KF4_STATE_HASH log of SCRIPT played as it is (its lines: pass, vblank, ...): where each of the
game's passes began. Every button and stick line from FROM_VBLANK on (the play loop's; the boot and the title stay
in vblanks) becomes a g<pass> line holding the same input over the passes that began in its vblanks. The result
plays the same as the script at the PS2's rate (the state hashes agree pass for pass), and gives the same input at
the same game time at any other rate.

Look and event lines (recordings) stay in vblanks: they cannot be put in game time.
"""
import bisect
import sys


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    script, hashes, start = sys.argv[1], sys.argv[2], int(sys.argv[3])
    passes = []
    for line in open(hashes):
        words = line.split()
        if len(words) >= 2:
            passes.append((int(words[0]), int(words[1])))
    vblanks = [v for _, v in passes]
    out = ["# %s in game time from vblank %d (tools/dt_pad_game_time.py, from %s)\n" % (script, start, hashes)]
    for line in open(script):
        body = line.split("#")[0].split()
        if not body or body[0].startswith("g") or int(body[0], 0) < start or body[1] in ("look", "event"):
            out.append(line)
            continue
        vblank = int(body[0], 0)
        rest = body[1:]
        held = int(rest[-1], 0) if len(rest) >= 2 and rest[-1].isdigit() else 6
        words = rest[:-1] if len(rest) >= 2 and rest[-1].isdigit() else rest
        first = bisect.bisect_left(vblanks, vblank)
        end = bisect.bisect_left(vblanks, vblank + held)
        if first >= len(passes):
            sys.exit("%s: vblank %d is past the hash log's last pass" % (script, vblank))
        if end == first:
            out.append("# (vblank %d for %d: no pass began in it) %s" % (vblank, held, line))
            continue
        comment = line.split("#", 1)[1].strip() if "#" in line else ""
        out.append("g%d %s %d    # vblank %d for %d%s\n" % (passes[first][0], " ".join(words), end - first, vblank, held,
                                                         "; " + comment if comment else ""))
    sys.stdout.writelines(out)


if __name__ == "__main__":
    main()
