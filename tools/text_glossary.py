#!/usr/bin/env python3
"""The game's own words in each language, side by side, for translating Holyland's own text (port/text/, docs/port/
DISCS.md "Holyland's own words"): the menus' 256 words read from each program, and the item and spell names from
each archive's param/item_nam.prm and param/magic.prm, all in the USA order.

    python3 tools/text_glossary.py --us kfiv_us.iso --europe "King's Field IV (Europe).iso" \\
        --japan "King's Field IV (Japan).iso" > glossary.tsv

Columns: kind, index, en (USA), en (Europe), fr, de, it, es, ja. Nothing of the disc's goes into the repository:
the glossary is for the translator's eyes.
"""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_disc_fixes import Iso  # noqa: E402
import jp_font_cells  # noqa: E402

# (release_text.c's disc_words: file offsets of the starts and glyphs, glyph count)
EUROPE_WORDS = {"en": (0x330950, 0x329660, 2629), "fr": (0x330B58, 0x32AAF0, 2973), "de": (0x330D60, 0x32C230, 2959),
                "it": (0x330F68, 0x32D950, 2974), "es": (0x331170, 0x32F090, 2899)}
JAPAN_WORDS = (0x329310, 0x328520, 1783)
EUROPE_ARCHIVES = {"en": "DATA/KF4_ENG.DAT", "fr": "DATA/KF4_FRA.DAT", "de": "DATA/KF4_GER.DAT",
                   "it": "DATA/KF4_ITA.DAT", "es": "DATA/KF4_SPA.DAT"}
CAPITALS = "ÁÀÄÂÇÉÈÊËÍÌÏÎÑÓÒÖÔÚÙÜÛ"
SMALL = "áàäâçéèêëíìïîñóòöôúùüû"
JP_CELLS = jp_font_cells.cells()
LATIN_CELLS = "0123456789(),.:<>*-+abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"  # cells 0 to 71; 72 a space
# the European menus' accented letters, from cell 150 (port/gs/shared/font_sheet.cpp's set 5; \x01 none)
EUROPE_CELLS = ("\x01" * 7 + "Ä" + "\x01" * 2 + "É" + "\x01" * 14 + "Ü" + "\x01" + "áàäâçéèêëíìïîñóòöôúùüûß¿" +
                "\x01" * 26 + "¡œŒ°" + "\x01" * 5 + "!?" + "\x01" * 5 + "/" + "\x01" * 6 + "&…’®@")


def half_width(cell):
    if cell < 95:
        return chr(0x20 + cell)
    if cell == 134:
        return "ß"
    if cell == 135:
        return "¡"
    if cell == 189:
        return "¿"
    if 145 <= cell < 145 + len(CAPITALS):
        return CAPITALS[cell - 145]
    if 167 <= cell < 167 + len(SMALL):
        return SMALL[cell - 167]
    return "<%d>" % cell


def decode(codes, europe=False):
    out = ""
    for c in codes:
        if c == 0xFFFF:
            break
        if c >= 0x800:
            out += half_width(c - 0x800)
        elif c == 72:
            out += " "
        elif c < len(LATIN_CELLS):
            out += LATIN_CELLS[c]
        elif europe and 150 <= c < 150 + len(EUROPE_CELLS) and EUROPE_CELLS[c - 150] != "\x01":
            out += EUROPE_CELLS[c - 150]
        elif not europe and c in JP_CELLS:
            out += JP_CELLS[c]
        else:
            out += "<%x>" % c
    return out


def u16s(data):
    return list(struct.unpack("<%dH" % (len(data) // 2), data[:len(data) // 2 * 2]))


def program_words(iso, where, europe):
    starts_offset, glyphs_offset, count = where
    boot = iso.find(iso.system_cnf_boot())
    iso.f.seek(boot[0] + starts_offset)
    starts = u16s(iso.f.read(512))
    iso.f.seek(boot[0] + glyphs_offset)
    glyphs = u16s(iso.f.read(count * 2))
    return [decode(glyphs[s:], europe) for s in starts]


def us_words():
    """the USA program's words, from the decomp's menu_draw.c"""
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "decomp", "src", "game", "ui", "menu_draw.c")
    text = open(root).read()

    def array(name):
        body = text[text.index(name):]
        body = body[body.index("{") + 1:body.index("};")]
        return [int(t, 0) for t in body.replace("\n", " ").split(",") if t.strip()]
    glyphs, starts = array("menu_word_glyphs["), array("menu_word_starts[")
    return [decode(glyphs[s:]) for s in starts[:256]]


def names(iso, archive, member, record, europe):
    members = iso.members(archive)
    if members is None or member not in members:
        return []
    data = iso.read(members[member])
    return [decode(u16s(data[r * record:r * record + 0x30]), europe) for r in range(len(data) // record)]


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--us", required=True)
    p.add_argument("--europe", required=True)
    p.add_argument("--japan", required=True)
    a = p.parse_args()
    us, eu, jp = Iso(a.us), Iso(a.europe), Iso(a.japan)
    langs = ["en", "fr", "de", "it", "es"]
    print("kind\tindex\tus\t" + "\t".join("eu_" + l for l in langs) + "\tja")

    words = {l: program_words(eu, EUROPE_WORDS[l], True) for l in langs}
    jwords = program_words(jp, JAPAN_WORDS, False)
    for i, w in enumerate(us_words()):
        row = [w] + [words[l][i] for l in langs] + [jwords[i]]
        if any(row):
            print("word\t%d\t%s" % (i, "\t".join(row)))

    for kind, member, record, jp_record in (("item", "param/item_nam.prm", 0x40, 0x40),
                                            ("spell", "param/magic.prm", 0x110, 0x110)):
        u = names(us, "DATA/KF4.DAT", member, record, False)
        e = {l: names(eu, EUROPE_ARCHIVES[l], member, record, True) for l in langs}
        j = names(jp, "DATA/KF4.DAT", member, jp_record, False)
        for i, n in enumerate(u):
            row = [n] + [(e[l][i] if i < len(e[l]) else "") for l in langs] + [j[i] if i < len(j) else ""]
            if any(row):
                print("%s\t%d\t%s" % (kind, i, "\t".join(row)))


if __name__ == "__main__":
    main()
