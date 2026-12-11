#!/usr/bin/env python3
"""Two dumps of the game's memory compared word by word, every differing word named (docs/plans/delta-time.md, V3).

    tools/dt_ramdiff.py DIR_A PASS_A DIR_B PASS_B [--exe out/linux-clang/kf4] [--parts ram,spr,data,bss]
                        [--ratio R] [--top N] [--tsv FILE]

The dumps are KF4_STATE_DUMP's (port/include/port/game_pass.h): DIR/pass_N.{ram,spr,data,bss} and DIR/layout.txt.
From one build (--exe, the program that wrote them), or from two (--exe-b, B's program): then the globals are
paired by name, and a word that differs only because it points at the same function or global, moved by the
rebuild (a 64-bit host pointer into the program's image, or a 32-bit EE address in its windows), counts as equal
(docs/plans/delta-time.md V1: a converted build against today's).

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
    """{part: (host start, size)}, and the image's EE windows [(host start, host end, EE base)]"""
    layout = {}
    windows = []
    with open(os.path.join(folder, "layout.txt")) as f:
        for line in f:
            words = line.split()
            if words and words[0] == "window":
                windows.append((int(words[1], 16), int(words[2], 16), int(words[3], 16)))
            elif len(words) == 3:
                layout[words[0]] = (int(words[1], 16), int(words[2], 16))
    return layout, windows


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
    @property
    def types(self):
        """the debug information's types, read the first time a global is named (slow)"""
        if self._types is None and self.elf.has_dwarf_info():
            self._types = Types(self.elf.get_dwarf_info())
        return self._types

    def __init__(self, exe):
        self.f = open(exe, "rb")
        elf = ELFFile(self.f)
        syms = []
        every = []
        for sec in elf.iter_sections():
            if sec.header.sh_type not in ("SHT_SYMTAB",):
                continue
            loaded = {i for i, x in enumerate(elf.iter_sections()) if x.header.sh_flags & 0x2}  # SHF_ALLOC
            for s in sec.iter_symbols():
                kind = s["st_info"]["type"]
                if not isinstance(s["st_shndx"], int) or s["st_shndx"] not in loaded:
                    continue  # (absolute, common, undefined, or in a section not loaded: not a place in the image)
                if kind in ("STT_OBJECT", "STT_FUNC") and s["st_value"] and s.name:
                    every.append((s["st_value"], s["st_size"], s.name))
                if kind == "STT_OBJECT" and s["st_size"] > 0:
                    syms.append((s["st_value"], s["st_size"], s.name))
        syms.sort()
        self.addrs = [s[0] for s in syms]
        self.syms = syms
        # functions and globals, for what a pointer points at (as the game's stable hash: the first name at a start)
        every.sort(key=lambda x: (x[0], x[2]))
        self.every = []
        for x in every:
            if self.every and self.every[-1][0] == x[0]:
                continue
            self.every.append(x)
        self.every_addrs = [x[0] for x in self.every]
        self.span = (self.every[0][0], self.every[-1][0] + max(1, self.every[-1][1])) if self.every else (0, 0)
        # each global by name (and its rank among those of the name, statics in several files), for another build
        ranks = defaultdict(int)
        self.by_name = {}
        for start, size, name in syms:
            self.by_name[(name, ranks[name])] = (start, size)
            ranks[name] += 1
        self.elf = elf
        self._types = None

    def target(self, addr):
        """(symbol, offset) of what `addr` points into, functions included, or None"""
        if not (self.span[0] <= addr < self.span[1]):
            return None
        i = bisect.bisect_right(self.every_addrs, addr) - 1
        if i < 0:
            return None
        start, size, name = self.every[i]
        if addr == start or addr - start < size:
            return name, addr - start
        return None
        self.elf = elf
        self._types = None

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


def pointed(data, off, syms, windows):
    """what the word at `off` points at in its own build, as (symbol, offset), or None: a 64-bit host pointer into the
    image (the 8 bytes holding it), or a 32-bit EE address in the image's windows"""
    base = off & ~7
    if base + 8 <= len(data):
        t = syms.target(struct.unpack_from("<Q", data, base)[0])
        if t is not None:
            return ("host",) + t
    word = struct.unpack_from("<I", data, off)[0]
    for start, end, ee_base in windows:
        if ee_base <= word < ee_base + (end - start):
            t = syms.target(start + (word - ee_base))
            return ("ee",) + t if t is not None else None
    return None


def globals_pairs(syms_a, syms_b, layout_a, layout_b, part):
    """(offset in A's part, offset in B's part, size) of each global of `part` that both builds have, by name"""
    start_a, size_a = layout_a[part]
    start_b, size_b = layout_b[part]
    ranks = defaultdict(int)
    out = []
    for start, size, name in syms_a.syms:
        rank = ranks[name]
        ranks[name] += 1
        if not (start_a <= start < start_a + size_a):
            continue
        other = syms_b.by_name.get((name, rank))
        if other is None or other[1] != size or not (start_b <= other[0] < start_b + size_b):
            print("note: %s is not in B's %s as it is in A's" % (name, part))
            continue
        out.append((start - start_a, other[0] - start_b, size))
    return out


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
    p.add_argument("--exe-b", help="B's program, when B is another build: pointers that only moved are equal")
    p.add_argument("--parts", default="ram,spr,data,bss")
    p.add_argument("--ratio", type=float, default=0.0)
    p.add_argument("--top", type=int, default=60)
    p.add_argument("--tsv")
    a = p.parse_args()

    for part in a.parts.split(","):
        if part not in PART_NAMES:
            sys.exit("dt_ramdiff: no part %r (%s)" % (part, ", ".join(PART_NAMES)))
    syms = Symbols(a.exe)
    syms_b = Symbols(a.exe_b) if a.exe_b else None
    rows, moved = compare(a.dir_a, a.pass_a, a.dir_b, a.pass_b, syms, syms_b, a.parts.split(","))
    report(rows, moved, syms_b is not None, a.ratio, a.top, a.tsv)


def compare(dir_a, pass_a, dir_b, pass_b, syms, syms_b, parts):
    """the words that differ, named: [(part, offset, symbol, where, word A, word B)], and how many only moved (a
    pointer to the same thing, in another build: syms_b given)"""
    layout_a, windows_a = read_layout(dir_a)
    layout_b, windows_b = read_layout(dir_b)
    rows = []
    moved = 0
    for part in parts:
        if layout_a.get(part) != layout_b.get(part) and syms_b is None:
            print("note: %s is at another place or size in the two dumps (another build? give --exe-b)" % part)
        da = read_part(dir_a, pass_a, part)
        db = read_part(dir_b, pass_b, part)
        base = layout_a[part][0]
        if syms_b is not None and part in ("data", "bss"):
            pairs = []
            for off_a, off_b, size in globals_pairs(syms, syms_b, layout_a, layout_b, part):
                for k in differing_words(da[off_a:off_a + size], db[off_b:off_b + size]):
                    pairs.append((off_a + k, off_b + k))
        else:
            pairs = [(off, off) for off in differing_words(da, db)]
        for off, off_b in pairs:
            wa = struct.unpack_from("<I", da, off)[0]
            wb = struct.unpack_from("<I", db, off_b)[0]
            if syms_b is not None:
                ta = pointed(da, off, syms, windows_a)
                if ta is not None and ta == pointed(db, off_b, syms_b, windows_b):
                    moved += 1
                    continue
            if part in ("data", "bss"):
                sym, path = syms.name(base + off)
                where = path or "(%s+0x%x: no symbol)" % (part, off)
            elif part == "ram":
                sym, where = None, "ram 0x%08x" % off
            else:
                sym, where = None, "spr 0x%04x" % off
            rows.append((part, off, sym, where, wa, wb))
    return rows, moved


def report(rows, moved, two_builds, ratio=0.0, top=60, tsv=None):
    # fold: per variable (or per 4 KB of RAM without symbols), count and first examples
    groups = defaultdict(list)
    for r in rows:
        key = (r[0], r[2]) if r[2] else (r[0], r[1] >> 12)
        groups[key].append(r)
    if two_builds:
        print("%d words differ only as pointers that moved with the build (equal)" % moved)
    print("%d words differ (%s)" % (len(rows), ", ".join("%s %d" % (pt, sum(1 for r in rows if r[0] == pt))
                                                          for pt in PART_NAMES if any(r[0] == pt for r in rows))))
    flagged = [r for r in rows if ratio and counter_like(r[4], r[5], ratio)]
    if ratio:
        print("%d words look like counters of passes (B about %g x A):" % (len(flagged), ratio))
        for r in flagged[:top]:
            print("  %-60s %10d -> %10d" % (r[3], r[4], r[5]))
    print("by variable, most words first:")
    for key, rs in sorted(groups.items(), key=lambda kv: -len(kv[1]))[:top]:
        first = rs[0]
        name = key[1] if isinstance(key[1], str) else "%s 0x%x..." % (key[0], key[1] << 12)
        print("  %5d  %-40s e.g. %-50s %08x -> %08x (%s -> %s)" % (
            len(rs), name, first[3], first[4], first[5], as_float(first[4]), as_float(first[5])))
    if tsv:
        with open(tsv, "w") as f:
            f.write("part\toffset\tsymbol\twhere\ta\tb\n")
            for r in rows:
                f.write("%s\t0x%x\t%s\t%s\t0x%08x\t0x%08x\n" % (r[0], r[1], r[2] or "", r[3], r[4], r[5]))


if __name__ == "__main__":
    main()
