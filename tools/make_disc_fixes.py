#!/usr/bin/env python3
"""Make port/platform/disc_fixes_data.h: what turns another release's data into the USA release's, wherever the data
is not language (docs/port/DISCS.md).

    python3 tools/make_disc_fixes.py --us kfiv_us.iso --other "King's Field IV (Japan).iso" \\
        --other "King's Field IV (Europe) (En,Fr,De,Es,It).iso" [--out port/platform/disc_fixes_data.h]

The game is our build of the USA program whatever the disc, and it must play the same: every archive member that is
not language (the maps, the creatures, the sounds, the parameters) is made byte for byte the USA one. Each fix is a
short list of steps, copies from the disc's own member and a few bytes written, keyed by the hash of the member it
applies to and checked against the hash of what it must make. Only those few bytes ship, never a member.

The language members (the messages, the menus, the fonts, the signs, the title's pictures, the automap's) are the
disc's. The item and spell parameters hold names and numbers: their names stay the disc's and their numbers become
the USA ones. The Japanese release's records have narrower name fields (items 15 codes, spells 16, against the USA's
23 and 24): its records are widened first, then fixed.

Fails when a member's fix writes more than LITERAL_LIMIT bytes, so that a real difference is seen and not shipped.
Every archive of every --other disc is read (the European disc has five).
"""
import argparse
import hashlib
import os
import struct
import sys

SECTOR = 2048
LITERAL_LIMIT = 4096  # bytes a member's fix may write

# members that are language: the disc's own, never fixed
LANGUAGE_PREFIXES = ("msg/", "menu/", "title/", "map_view/")
LANGUAGE_MEMBERS = ("font.tmr", "font.txc", "pause.tx2")  # pause.tx2: the word Pause

# members of named records: (record size, the USA name field's bytes); a narrower field is widened to it
NAMED_RECORDS = {
    "param/item_nam.prm": (0x40, 0x2E),
    "param/magic.prm": (0x110, 0x30),
}

# the archives a disc may have (port/platform/disc_release.c)
ARCHIVES = ("DATA/KF4.DAT", "DATA/KF4_ENG.DAT", "DATA/KF4_FRA.DAT", "DATA/KF4_GER.DAT", "DATA/KF4_ITA.DAT",
            "DATA/KF4_SPA.DAT")


def fnv1a64(data, skip=None):
    """port/platform/disc_fixes.c's hash; skip(offset) True leaves a byte out"""
    h = 0xCBF29CE484222325
    if skip is None:
        for b in data:
            h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
        return h
    for i, b in enumerate(data):
        if not skip(i):
            h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


class Iso:
    def __init__(self, path):
        self.f = open(path, "rb")
        self.f.seek(16 * SECTOR)
        pvd = self.f.read(SECTOR)
        if pvd[1:6] != b"CD001":
            sys.exit("make_disc_fixes: %s is not an ISO 9660 image" % path)
        root = pvd[156:190]
        self.root = struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0]

    def _records(self, extent, size):
        self.f.seek(extent * SECTOR)
        data = self.f.read(size)
        at = 0
        while at < len(data):
            length = data[at]
            if length == 0:
                at = (at // SECTOR + 1) * SECTOR
                continue
            rec = data[at:at + length]
            name = rec[33:33 + rec[32]].decode("latin-1").split(";")[0]
            yield name, struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0]
            at += length

    def find(self, path):
        extent, size = self.root
        for part in path.split("/"):
            for name, e, s in self._records(extent, size):
                if name.upper() == part.upper():
                    extent, size = e, s
                    break
            else:
                return None
        return extent * SECTOR, size

    def system_cnf_boot(self):
        found = self.find("SYSTEM.CNF")
        if found is None:
            return ""
        self.f.seek(found[0])
        text = self.f.read(found[1]).decode("latin-1").upper()
        at = text.find("CDROM0:")
        if at < 0:
            return ""
        boot = text[at + 7:].lstrip("\\/")
        return boot.split(";")[0].split()[0]

    def members(self, archive):
        found = self.find(archive)
        if found is None:
            return None
        start, _ = found
        self.f.seek(start)
        head = self.f.read(0x40)
        count = struct.unpack_from("<I", head, 4)[0]
        table = self.f.read(count * 0x40)
        out = {}
        for i in range(count):
            row = table[i * 0x40:(i + 1) * 0x40]
            name = row[:0x34].split(b"\0")[0].decode("latin-1")
            size, offset = struct.unpack_from("<I", row, 0x34)[0], struct.unpack_from("<I", row, 0x3C)[0]
            out[name] = (start + offset, size)
        return out

    def read(self, where):
        self.f.seek(where[0])
        return self.f.read(where[1])


def is_language(name):
    return name.startswith(LANGUAGE_PREFIXES) or name in LANGUAGE_MEMBERS


def widened(data, record, name_from, name_to):
    """records whose name field is name_from bytes, made name_to wide: the name, 0xFFFF codes, then the rest,
    cut to the record's size"""
    out = bytearray()
    for r in range(len(data) // record):
        rec = data[r * record:(r + 1) * record]
        out += rec[:name_from] + b"\xff" * (name_to - name_from) + rec[name_from:record - (name_to - name_from)]
    return bytes(out)


def name_width(data, record, usa_width):
    """the name field's width in a release's records: the USA one, or narrower by 16 (the Japanese release), told by
    where the first record's 0xFFFF end codes stop"""
    rec = data[:record]
    narrow = usa_width - 16
    if rec[narrow - 2:narrow] == b"\xff\xff" and rec[usa_width - 2:usa_width] != b"\xff\xff":
        return narrow
    return usa_width


def common_run(a, ai, b, bi):
    """how many bytes from a[ai] equal those from b[bi]"""
    n = 0
    step = 4096
    while step >= 1:
        while ai + n + step <= len(a) and bi + n + step <= len(b) and a[ai + n:ai + n + step] == b[bi + n:bi + n + step]:
            n += step
        step //= 8 if step > 8 else 2
    return n


def steps(source, target):
    """steps that make target from source: ('copy', source offset, length) and ('write', bytes)"""
    block = 32
    index = {}
    for i in range(0, len(source) - block + 1, 4):
        index.setdefault(source[i:i + block], i)
    out = []
    literal = bytearray()
    t = 0
    s = 0  # where the source would go on
    while t < len(target):
        n = common_run(source, s, target, t) if s < len(source) else 0
        if n < 8:
            found = index.get(target[t:t + block]) if t + block <= len(target) else None
            if found is not None:
                s = found
                n = common_run(source, s, target, t)
        if n >= 8 or (n > 0 and t + n == len(target)):
            if literal:
                out.append(("write", bytes(literal)))
                literal = bytearray()
            out.append(("copy", s, n))
            t += n
            s += n
        else:
            literal.append(target[t])
            t += 1
            s += 1
    if literal:
        out.append(("write", bytes(literal)))
    return out


def apply_steps(source, ops):
    out = bytearray()
    for op in ops:
        if op[0] == "copy":
            out += source[op[1]:op[1] + op[2]]
        else:
            out += op[1]
    return bytes(out)


def name_skip(record, width):
    return lambda i: (i % record) < width


def fix_member(name, usa, other):
    """the fix for one member, or None when there is nothing to fix"""
    widen = None
    skip = None
    source = other
    target = usa
    if name in NAMED_RECORDS:
        record, usa_width = NAMED_RECORDS[name]
        width = name_width(other, record, usa_width)
        widen = (record, width, usa_width)  # (from == to: names kept, not widened)
        if width != usa_width:
            source = widened(other, record, width, usa_width)
        # the target: the USA numbers under the disc's names
        target = bytearray(usa)
        for r in range(len(usa) // record):
            target[r * record:r * record + usa_width] = source[r * record:r * record + usa_width]
        target = bytes(target)
        skip = name_skip(record, usa_width)
    if source == target and source == other:
        return None
    ops = steps(source, target) if source != target else [("copy", 0, len(source))]
    if apply_steps(source, ops) != target:
        sys.exit("make_disc_fixes: %s: the steps do not make the USA member" % name)
    written = sum(len(op[1]) for op in ops if op[0] == "write")
    if written > LITERAL_LIMIT:
        sys.exit("make_disc_fixes: %s writes %d bytes to become the USA one: more than a fix (raise LITERAL_LIMIT only "
                 "if it is understood)" % (name, written))
    return {
        "name": name,
        "input_hash": fnv1a64(other),
        "input_size": len(other),
        "output_hash": fnv1a64(target, skip),
        "output_size": len(target),
        "widen": widen,
        "ops": ops,
        "written": written,
    }


def c_bytes(data):
    return ", ".join("0x%02X" % b for b in data)


def write_header(path, fixes, sources):
    lines = [
        "/* Made by tools/make_disc_fixes.py: do not edit. The data fixes of port/platform/disc_fixes.c, from",
    ]
    for s in sources:
        lines.append("   %s" % s)
    lines += [
        "   Each turns a release's archive member into the USA release's (its name fields kept where it has names). */",
        "",
    ]
    for k, fix in enumerate(fixes):
        writes = [op for op in fix["ops"] if op[0] == "write"]
        for j, op in enumerate(writes):
            lines.append("static const unsigned char fix%d_write%d[] = {%s};" % (k, j, c_bytes(op[1])))
        lines.append("static const DiscFixStep fix%d_steps[] = {" % k)
        j = 0
        for op in fix["ops"]:
            if op[0] == "copy":
                lines.append("    {%du, %du, NULL}," % (op[1], op[2]))
            else:
                lines.append("    {0u, %du, fix%d_write%d}," % (len(op[1]), k, j))
                j += 1
        lines.append("};")
        lines.append("")
    lines.append("static const DiscFix disc_fixes[] = {")
    for k, fix in enumerate(fixes):
        widen = fix["widen"] or (0, 0, 0)
        lines.append("    {\"%s\", 0x%016XULL, %du, 0x%016XULL, %du, {%du, %du, %du}, fix%d_steps, %d}, /* %s */" % (
            fix["name"], fix["input_hash"], fix["input_size"], fix["output_hash"], fix["output_size"], widen[0],
            widen[1], widen[2], k, len(fix["ops"]), ", ".join(fix["from"])))
    lines.append("};")
    lines.append("")
    with open(path, "w") as f:
        f.write("\n".join(lines))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--us", required=True, help="the USA release's disc image (SLUS-20318)")
    parser.add_argument("--other", action="append", required=True, help="another release's disc image")
    parser.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "..", "port", "platform",
                                                      "disc_fixes_data.h"))
    args = parser.parse_args()

    us = Iso(args.us)
    if us.system_cnf_boot() != "SLUS_203.18":
        sys.exit("make_disc_fixes: --us is not the USA release")
    us_members = us.members("DATA/KF4.DAT")
    us_data = {}
    fixes = {}  # (name, input hash) -> fix
    sources = []
    for path in args.other:
        disc = Iso(path)
        boot = disc.system_cnf_boot()
        for archive in ARCHIVES:
            members = disc.members(archive)
            if members is None:
                continue
            label = "%s %s" % (boot, archive.split("/")[-1])
            sources.append(label)
            count = 0
            for name, where in sorted(members.items()):
                if name not in us_members or is_language(name):
                    continue
                other = disc.read(where)
                if name not in us_data:
                    us_data[name] = us.read(us_members[name])
                usa = us_data[name]
                if other == usa:
                    continue
                key = (name, fnv1a64(other))
                if key in fixes:
                    fixes[key]["from"].append(label)
                    continue
                fix = fix_member(name, usa, other)
                if fix is None:
                    continue
                fix["from"] = [label]
                fixes[key] = fix
                count += 1
                print("%s: %s, %d steps, %d bytes written%s" % (label, name, len(fix["ops"]), fix["written"],
                                                                 ", records widened" if fix["widen"] and fix["widen"][1] != fix["widen"][2] else ""))
            print("%s: %d fixes" % (label, count))
    ordered = sorted(fixes.values(), key=lambda f: (f["name"], f["input_hash"]))
    write_header(args.out, ordered, sources)
    total = sum(f["written"] for f in ordered)
    print("%s: %d fixes, %d bytes written in all" % (os.path.normpath(args.out), len(ordered), total))


if __name__ == "__main__":
    main()
