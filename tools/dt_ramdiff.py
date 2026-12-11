#!/usr/bin/env python3
"""Two dumps of the game's memory compared word by word, every differing word named (docs/plans/delta-time.md, V3).

    tools/dt_ramdiff.py DIR_A PASS_A DIR_B PASS_B [--exe out/linux-clang/kf4] [--parts ram,spr,data,bss]
                        [--ratio R] [--top N] [--tsv FILE]

The dumps are KF4_STATE_DUMP's (port/include/port/game_pass.h): DIR/pass_N.{ram,spr,data,bss} and DIR/layout.txt.
Both must come from the same build (--exe, the program that wrote them).

Each differing 4-byte word is named:
- in the globals (data, bss): the program's symbol and, from its debug information, the field path inside it
  (`player_state.position.y`, `entity_pool[12].timer`);
- in game RAM: its EE address, and the symbol of a global that points into the block holding it where one does
  (not yet: listed by address);
- in the scratchpad: its offset.

Words are printed as hex, as an integer and as a float. A run of differing words in one variable is folded into one
line with its count. --ratio R flags the words that are small whole numbers on both sides and differ by about R times
(B = R * A): a counter of passes not converted to game time, when B ran at R times A's rate (Orpheus' method).
--tsv writes every differing word, named, for other tools.
"""
import argparse
import bisect
import os
import struct
import sys
from collections import defaultdict

try:
    from elftools.elf.elffile import ELFFile
except ImportError:  # pragma: no cover
    sys.exit("dt_ramdiff: needs pyelftools (pip install pyelftools)")

PART_NAMES = ("ram", "spr", "data", "bss")


def read_layout(folder):
    layout = {}
    with open(os.path.join(folder, "layout.txt")) as f:
        for line in f:
            name, start, size = line.split()
            layout[name] = (int(start, 16), int(size, 16))
    return layout


# ---- Symbols and their types (the program's ELF and DWARF) ------------------------------------------------------

class Types:
    """Field paths inside a global from its DWARF type: offset -> 'name.field[3].x'."""

    def __init__(self, dwarf):
        self.dwarf = dwarf
        self.var_type = {}  # global's name -> its type DIE
        for cu in dwarf.iter_CUs():
            for die in cu.iter_DIEs():
                if die.tag != "DW_TAG_variable" or "DW_AT_type" not in die.attributes:
                    continue
                name = die.attributes.get("DW_AT_name")
                if name is None or "DW_AT_location" not in die.attributes and "DW_AT_specification" not in die.attributes:
                    continue
                n = name.value.decode(errors="replace")
                if n not in self.var_type:
                    self.var_type[n] = die.get_DIE_from_attribute("DW_AT_type")

    @staticmethod
    def strip(die):
        while die is not None and die.tag in ("DW_TAG_typedef", "DW_TAG_const_type", "DW_TAG_volatile_type",
                                              "DW_TAG_atomic_type"):
            if "DW_AT_type" not in die.attributes:
                return None
            die = die.get_DIE_from_attribute("DW_AT_type")
        return die

    def size_of(self, die):
        die = self.strip(die)
        if die is None:
            return 0
        if "DW_AT_byte_size" in die.attributes:
            return die.attributes["DW_AT_byte_size"].value
        if die.tag == "DW_TAG_array_type":
            elem = die.get_DIE_from_attribute("DW_AT_type")
            count = 1
            for sub in die.iter_children():
                if sub.tag == "DW_TAG_subrange_type":
                    if "DW_AT_count" in sub.attributes:
                        count *= sub.attributes["DW_AT_count"].value
                    elif "DW_AT_upper_bound" in sub.attributes:
                        count *= sub.attributes["DW_AT_upper_bound"].value + 1
            return count * self.size_of(elem)
        return 0

    def path(self, name, offset):
        die = self.var_type.get(name)
        out = name
        depth = 0
        while die is not None and depth < 16:
            depth += 1
            die = self.strip(die)
            if die is None:
                break
            if die.tag == "DW_TAG_array_type":
                elem = die.get_DIE_from_attribute("DW_AT_type")
                es = self.size_of(elem)
                if es <= 0:
                    break
                out += "[%d]" % (offset // es)
                offset %= es
                die = elem
            elif die.tag in ("DW_TAG_structure_type", "DW_TAG_union_type"):
                hit = None
                for m in die.iter_children():
                    if m.tag != "DW_TAG_member" or "DW_AT_data_member_location" not in m.attributes:
                        continue
                    loc = m.attributes["DW_AT_data_member_location"].value
                    if not isinstance(loc, int):
                        continue
                    ms = self.size_of(m.get_DIE_from_attribute("DW_AT_type"))
                    if loc <= offset < loc + max(ms, 1):
                        hit = (m, loc)
                        if die.tag == "DW_TAG_structure_type":
                            break
                if hit is None:
                    break
                m, loc = hit
                mname = m.attributes.get("DW_AT_name")
                out += "." + (mname.value.decode(errors="replace") if mname else "?")
                offset -= loc
                die = m.get_DIE_from_attribute("DW_AT_type")
            else:
                break
        if offset:
            out += "+%d" % offset
        return out


class Symbols:
    def __init__(self, exe):
        self.f = open(exe, "rb")
        elf = ELFFile(self.f)
        syms = []
        for sec in elf.iter_sections():
            if sec.header.sh_type not in ("SHT_SYMTAB",):
                continue
            for s in sec.iter_symbols():
                if s["st_info"]["type"] == "STT_OBJECT" and s["st_size"] > 0:
                    syms.append((s["st_value"], s["st_size"], s.name))
        syms.sort()
        self.addrs = [s[0] for s in syms]
        self.syms = syms
        self.types = Types(elf.get_dwarf_info()) if elf.has_dwarf_info() else None

    def name(self, addr):
        """(symbol, field path) of the global holding `addr`, or (None, None)"""
        i = bisect.bisect_right(self.addrs, addr) - 1
        if i < 0:
            return None, None
        start, size, sym = self.syms[i]
        if addr >= start + size:
            return None, None
        off = addr - start
        if self.types is not None:
            return sym, self.types.path(sym, off)
        return sym, "%s+%d" % (sym, off)


# ---- The diff ---------------------------------------------------------------------------------------------------

def read_part(folder, pass_n, part):
    path = os.path.join(folder, "pass_%d.%s" % (pass_n, part))
    with open(path, "rb") as f:
        return f.read()


def differing_words(a, b):
    """offsets (4-aligned) of the words that differ; fast over equal stretches"""
    n = min(len(a), len(b))
    chunk = 4096
    for base in range(0, n, chunk):
        if a[base:base + chunk] == b[base:base + chunk]:
            continue
        end = min(base + chunk, n)
        for off in range(base, end - 3, 4):
            if a[off:off + 4] != b[off:off + 4]:
                yield off


def as_float(word):
    v = struct.unpack("<f", struct.pack("<I", word))[0]
    return "%.6g" % v if v == v and abs(v) < 1e30 else "-"


def counter_like(va, vb, ratio):
    """small whole numbers both, B about `ratio` times A"""
    if not (0 < va < 1000000 and 0 < vb < 1000000):
        return False
    return abs(vb - va * ratio) <= max(2, 0.05 * va * ratio)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("dir_a")
    p.add_argument("pass_a", type=int)
    p.add_argument("dir_b")
    p.add_argument("pass_b", type=int)
    p.add_argument("--exe", default="out/linux-clang/kf4")
    p.add_argument("--parts", default="ram,spr,data,bss")
    p.add_argument("--ratio", type=float, default=0.0)
    p.add_argument("--top", type=int, default=60)
    p.add_argument("--tsv")
    a = p.parse_args()

    layout_a = read_layout(a.dir_a)
    layout_b = read_layout(a.dir_b)
    syms = Symbols(a.exe)
    rows = []
    for part in a.parts.split(","):
        if part not in PART_NAMES:
            sys.exit("dt_ramdiff: no part %r (%s)" % (part, ", ".join(PART_NAMES)))
        if layout_a.get(part) != layout_b.get(part):
            print("note: %s is at another place or size in the two dumps (another build?)" % part)
        da = read_part(a.dir_a, a.pass_a, part)
        db = read_part(a.dir_b, a.pass_b, part)
        base = layout_a[part][0]
        for off in differing_words(da, db):
            wa = struct.unpack_from("<I", da, off)[0]
            wb = struct.unpack_from("<I", db, off)[0]
            if part in ("data", "bss"):
                sym, path = syms.name(base + off)
                where = path or "(%s+0x%x: no symbol)" % (part, off)
            elif part == "ram":
                sym, where = None, "ram 0x%08x" % off
            else:
                sym, where = None, "spr 0x%04x" % off
            rows.append((part, off, sym, where, wa, wb))

    # fold: per variable (or per 4 KB of RAM without symbols), count and first examples
    groups = defaultdict(list)
    for r in rows:
        key = (r[0], r[2]) if r[2] else (r[0], r[1] >> 12)
        groups[key].append(r)
    print("%d words differ (%s)" % (len(rows), ", ".join("%s %d" % (pt, sum(1 for r in rows if r[0] == pt))
                                                          for pt in PART_NAMES if any(r[0] == pt for r in rows))))
    flagged = [r for r in rows if a.ratio and counter_like(r[4], r[5], a.ratio)]
    if a.ratio:
        print("%d words look like counters of passes (B about %g x A):" % (len(flagged), a.ratio))
        for r in flagged[:a.top]:
            print("  %-60s %10d -> %10d" % (r[3], r[4], r[5]))
    print("by variable, most words first:")
    for key, rs in sorted(groups.items(), key=lambda kv: -len(kv[1]))[:a.top]:
        first = rs[0]
        name = key[1] if isinstance(key[1], str) else "%s 0x%x..." % (key[0], key[1] << 12)
        print("  %5d  %-40s e.g. %-50s %08x -> %08x (%s -> %s)" % (
            len(rs), name, first[3], first[4], first[5], as_float(first[4]), as_float(first[5])))
    if a.tsv:
        with open(a.tsv, "w") as f:
            f.write("part\toffset\tsymbol\twhere\ta\tb\n")
            for r in rows:
                f.write("%s\t0x%x\t%s\t%s\t0x%08x\t0x%08x\n" % (r[0], r[1], r[2] or "", r[3], r[4], r[5]))


if __name__ == "__main__":
    main()
