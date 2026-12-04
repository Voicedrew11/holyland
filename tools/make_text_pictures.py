#!/usr/bin/env python3
"""Writes port/gs/shared/text_pictures_data.h: what the scene renderer needs to draw the game's word pictures again
in IPA P Mincho (port/gs/shared/text_pictures.h). Committed: building the port needs neither the font nor the disc,
only changing the words does.

    python3 tools/make_text_pictures.py --iso kfiv_us.iso [--iso kfiv_pal.iso --iso kfiv_jp.iso]
                                        [--font port/ui/res/fonts/HolylandMincho.ttf]

Needs numpy, Pillow (pip install numpy pillow). Each disc gives its pictures' texels, of which only a hash is written
(to know the picture when the game sends it); the font gives the letters, written as pictures of text, which the IPA
Font License (third_party/ipa-fonts/) lets us ship. Only the discs given are written: give all three.

The pictures, in menu/menu.tmx of each disc and language (docs/port/DISCS.md; each archive has them in other blocks):
its 21 buttons (256 x 64, a word on a blue glow) and the sheet of button hints (512 x 512: ":Back", ":Confirm" and so
on beside the controller's buttons, on nothing). The words are the disc's, as they read, except where the European
disc left a word in English or cut one short (WORDS' notes): those are written in the language. A picture two discs
share (the European disc reuses some of the USA disc's) has each disc's words; the port picks by the disc played.
The title's and game over's choices (title/title_menu1-5.tm2, title/gameover_*.tm2) are left as the disc has them:
their typewriter letters are not the Mincho the rest is redrawn in.
Each word is given by the part of its picture it is in (a region, in texels) and the rows its capitals stand on;
where the old word's ink lies inside the region is found by the port each time, from the picture.
"""
import argparse
import os
import struct
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "port", "gs", "shared", "text_pictures_data.h")
FONT = os.path.join(ROOT, "port", "ui", "res", "fonts", "HolylandMincho.ttf")

SCALE = 4  # (text_picture_scale: the finer picture's texels across one of the game's)
CAP = 20 * SCALE  # (the letters' capitals' height, in finer texels: the menu buttons', drawn as they are)
SUPERSAMPLE = 4  # (each letter drawn this much finer, then averaged: smooth edges)
STROKE = 2  # (supersampled pixels added round each stroke: IPA P Mincho's hairlines a little firmer)

# Each disc's pictures: {disc: (button words by block, hint words by place)}; disc is as port_disc_played names it.
# A button word is centred on its glow; FIT words (the Japanese disc's) are sized to the game's ink, top to bottom,
# not to capitals' rows. A hint is (word, column, row[, region's right edge]).
BUTTON = (0, 10, 256, 56)
US_BUTTONS = {14: "Load", 15: "Quit", 16: "Load Data", 17: "Settings", 18: "Key Config", 19: "Buy", 20: "Upgrade",
              21: "Repair", 22: "Sell", 23: "Receive", 24: "Item", 25: "Save Data", 26: "Brightness", 27: "Magic",
              28: "Equipment", 29: "Status", 30: "Keys", 31: "Journal", 32: "Arrange", 33: "System", 38: "Exchange"}
US_HINTS = [(":Back", 0, 0), (":Back", 0, 1), (":Status", 0, 2), (":Low", 0, 3), (":List", 0, 4),
            (":Hide/Show", 1, 0), (":Select", 1, 1), (":Confirm", 1, 2), (":High", 1, 3), (":Next Page", 1, 4),
            (":Back", 2, 0), (":Keys", 2, 1), (":Items", 2, 2)]


def hints_of(column0, column1, column2):
    """the 3 x 5 grid of hints, each column's words top down (None: no hint there)"""
    out = []
    for column, words in enumerate((column0, column1, column2)):
        for row, word in enumerate(words):
            if word is not None:
                out.append((word, column, row) if isinstance(word, str) else (word[0], column, row, word[1]))
    return out


WORDS = {
    "SLUS-20318 en": ("KF4.DAT", 1, US_BUTTONS, US_HINTS),
    "SLES-50920 en": ("KF4_ENG.DAT", 37, {
        11: "Load", 12: "Quit", 13: "Load Data", 14: "Settings", 15: "Button Config", 16: "Buy", 17: "Upgrade",
        18: "Repair", 19: "Sell", 20: "Receive", 21: "Item", 22: "Save Data", 23: "Brightness", 24: "Magic",
        25: "Equipment", 26: "Status", 27: "Keys", 28: "Diary", 29: "Arrange", 30: "System", 35: "Swap"},
        hints_of([":Back", ":Back", ":Status", ":Low", ":List"],
                 [":Hide/Show", ":Select", ":Verify", ":High", ":Next Page"],
                 [":Back", ":Keys", ":Items"])),
    # (the disc's "Upg." is English: "Amél."; its ":Sélectione" misspelt)
    "SLES-50920 fr": ("KF4_FRA.DAT", 22, {
        1: "Ech.", 2: "Clés", 3: "Amél.", 4: "Cadre", 5: "Ven.", 6: "Statut", 7: "Système", 8: "Sauve data",
        9: "Magie", 10: "Charge", 11: "Charge data", 12: "Arrête", 13: "Rec.", 14: "Rep.", 15: "Journal",
        16: "Article", 17: "Equipement", 18: "Ach.", 19: "touche Config", 20: "Eclat", 21: "Arrange"},
        hints_of([":Arrière", ":Arrière", ":Statut", ":Bas", ":Liste"],
                 [":Cache/Vue", ":Sélectionne", ":Vérifie", ":Haut", ":Autre page"],
                 [":Arrière", ":Clés", ":Articles"])),
    # (the disc's "Quit", ":Hide/Show" and ":Next Page" are English; "Ladung" is a cargo, not loading; its
    # ":SchlüsselStatut" runs past its hint's sprite)
    "SLES-50920 de": ("KF4_GER.DAT", 21, {
        1: "Tauschen", 2: "Schlüssel", 3: "Aufwerten", 4: "Einstellung", 5: "Verkaufen", 6: "Status", 7: "System",
        8: "Daten speichern", 9: "Magie", 10: "Laden", 11: "Daten laden", 12: "Beenden", 13: "Erhalten",
        14: "Reparatur", 15: "Tagebuch", 16: "Teile", 17: "Ausrüstung", 18: "Kaufen", 19: "Helligkeit",
        20: "Einrichten", 39: "Taste Konfig"},
        hints_of([":Zurück", ":Zurück", ":Zustand", ":Niedrig", ":Liste"],
                 [":Ein/Aus", ":Auswahl", ":Bestätigen", ":Hoch", ":Weiter"],
                 [":Zurück", (":Schlüssel", 500), ":Artikel"])),
    # (the disc's ":Hide/Show" is English)
    "SLES-50920 it": ("KF4_ITA.DAT", 22, {
        1: "Cambia", 2: "Chiavi", 3: "Migliora", 4: "Valori definiti", 5: "Vendi", 6: "Stato", 7: "Sistema",
        8: "Salvaguarda Dati", 9: "Magico", 10: "Caricamento", 11: "Carica Dati", 12: "Esci", 13: "Ricevi",
        14: "Ripara", 15: "Agenda", 16: "Articolo", 17: "Equipaggio", 18: "Compra", 19: "Tasto Config",
        20: "Chiarezza", 21: "Preparazione"},
        hints_of([":Indietro", ":Indietro", ":Stato", ":Basso", ":Lista"],
                 [":Nascondi", ":Seleziona", ":Verifica", ":Alto", ":Gira Pag."],
                 [":Indietro", ":Chiavi", ":Articoli"])),
    # (the disc's "Settings", "Status", ":Status" and ":Select" are English)
    "SLES-50920 es": ("KF4_SPA.DAT", 21, {
        1: "Cambiar", 2: "Teclas", 3: "Actualizar", 4: "Opciones", 5: "Vende", 6: "Estado", 7: "Sistema",
        8: "Grabar data", 9: "Magia", 10: "Cargar", 11: "Cargar data", 12: "Abandonar", 13: "Recibir",
        14: "Repara", 15: "Diario", 16: "Pieza", 17: "Equipo", 18: "Compra", 19: "Luminosidad", 20: "Arreglar",
        39: "Botón Config"},
        hints_of([":Atrás", ":Atrás", ":Estado", ":Bajo", ":Lista"],
                 [":Esconder/Mostrar", ":Elegir", ":Verificar", ":Alto", ":Prox Pag"],
                 [":Atrás", ":Teclas", ":Piezas"])),
    # (its hints are in English capitals on the disc: kept)
    "SLPS-25057 ja": ("KF4.DAT", 1, {
        14: "ロードゲーム", 15: "ゲーム終了", 16: "データロード", 17: "オプション設定", 18: "操作キー変更",
        19: "購入", 20: "強化", 21: "修理", 22: "売却", 23: "受取", 24: "アイテム使用", 25: "データセーブ",
        26: "輝度設定", 27: "補助魔法詠唱", 28: "装備変更", 29: "詳細ステータス", 30: "キーリスト", 31: "回想",
        32: "アイテム整理", 33: "システム", 38: "交換"},
        hints_of([":EXIT", ":CANCEL", ":GUIDE", ":DOWN", ":LIST"],
                 [":TOGGLE", ":CHANGE", ":OK", ":GAIN", ":TURN PAGE"],
                 [":QUIT", ":KEY LIST", ":ITEM LIST"])),
}


def hint(word, column, row, right=None):
    x0, x1 = ((88, 190), (215, 322), (343, 440))[column]  # (from each colon to before the next column's buttons)
    baseline = 88 + 32 * row
    return (word, (x0, baseline - 18, right or x1, baseline + 5), baseline - 13, baseline, "LEFT")


def is_cjk(word):
    return any(ord(c) >= 0x3000 for c in word)


def disc_archives(iso_path):
    """{disc key: archive member reader} of a disc image: make_button_pictures' finding of the archives"""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from make_button_pictures import disc_archives as archives_of
    iso, found = archives_of(iso_path)
    return {disc: (lambda archive=archive: iso.read(iso.members(archive)[TMX])) for disc, archive in found}


TMX = "menu/menu.tmx"


def picture(data, block):
    """(width, height, indices, RGBA colours) of a PSMT8 .tmx block"""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from make_button_pictures import sheet_picture
    width, height, indices, colours = sheet_picture(data, block)
    return width, height, indices.tobytes(), colours


def ink_rows(colours, region):
    """the first and past-the-last rows of the game's word's ink in a region (text_pictures.cpp's is_ink)"""
    x0, y0, x1, y1 = region
    rows = []
    for y in range(y0, y1):
        for x in range(x0, x1):
            r, g, b = (int(v) for v in colours[y][x][:3])
            if min(r, g, b) > 150 and max(r, g, b) - min(r, g, b) < 45:
                rows.append(y)
                break
    return rows[0], rows[-1] + 1


def fitted_rows(glyphs, word, top, bottom):
    """cap top and baseline rows that make the word's ink span rows top to bottom (text_pictures.cpp draws a word's
    letters (baseline - cap_top) / CAP times their size, the baseline under its row)"""
    ascent = max(glyphs[c][1] for c in word if glyphs[c][3])
    descent = max(glyphs[c][3] - glyphs[c][1] for c in word if glyphs[c][3])
    scale = (bottom - top) * SCALE / (ascent + descent)  # (finer texels a letter's texel)
    baseline = top + ascent * scale / SCALE
    return round(baseline - scale * CAP / SCALE), round(baseline)


def fnv1a(data):
    h = 0xCBF29CE484222325
    for b in data:
        h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


def letters(font_path, characters):
    """{character: (left, top, width, height, advance, coverage bytes)}, in finer texels from the pen on the
    baseline; capitals CAP tall"""
    probe = ImageFont.truetype(font_path, 1000)
    cap = -probe.getbbox("H", anchor="ls")[1]
    font = ImageFont.truetype(font_path, round(1000 * CAP * SUPERSAMPLE / cap))
    out = {}
    pad = 4 * SUPERSAMPLE
    for ch in sorted(characters):
        if ch == " ":
            out[ch] = (0, 0, 0, 0, round(font.getlength(ch) / SUPERSAMPLE), b"")
            continue
        l, t, r, b = font.getbbox(ch, anchor="ls", stroke_width=STROKE)
        # (drawn with the pen at a whole finer texel, so the supersampled box lands on finer texels)
        x0 = (l - pad) // SUPERSAMPLE * SUPERSAMPLE
        y0 = (t - pad) // SUPERSAMPLE * SUPERSAMPLE
        x1 = -(-(r + pad) // SUPERSAMPLE) * SUPERSAMPLE
        y1 = -(-(b + pad) // SUPERSAMPLE) * SUPERSAMPLE
        im = Image.new("L", (x1 - x0, y1 - y0), 0)
        ImageDraw.Draw(im).text((-x0, -y0), ch, font=font, fill=255, anchor="ls", stroke_width=STROKE,
                                stroke_fill=255)
        im = im.resize((im.width // SUPERSAMPLE, im.height // SUPERSAMPLE), Image.BOX)
        box = im.getbbox()
        im = im.crop(box)
        left = x0 // SUPERSAMPLE + box[0]
        top = -(y0 // SUPERSAMPLE + box[1])  # (rows above the baseline)
        out[ch] = (left, top, im.width, im.height, round(font.getlength(ch) / SUPERSAMPLE), im.tobytes())
    return out


def c_string(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def write_header(glyphs, pictures):
    lines = [
        "// Generated by tools/make_text_pictures.py from IPA P Mincho (third_party/ipa-fonts/) and the disc's word",
        "// pictures' hashes: do not edit. What port/gs/shared/text_pictures.h draws.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        "namespace pcr::text_pictures_data {",
        "",
        f"constexpr uint32_t scale = {SCALE};",
        f"constexpr uint32_t cap_height = {CAP}; // (finer texels)",
        "",
        "// A letter: its picture's place from the pen on the baseline (left; top, rows above it), in finer texels",
        "struct Glyph {",
        "    char32_t character;",
        "    int16_t left, top;",
        "    uint16_t width, height, advance;",
        "    uint32_t start; // (in coverage)",
        "};",
        "",
        "enum class Background { Glow, Plain };",
        "enum class Align { Left, Centre };",
        "",
        "struct Word {",
        "    const char *text;",
        "    uint16_t x0, y0, x1, y1;    // (the region it is in, texels)",
        "    uint16_t cap_top, baseline; // (rows)",
        "    Align align;",
        "};",
        "",
        "struct Picture {",
        "    const char *discs; // (each disc and language whose picture it is, as \" SLES-50920 de \": spaces round each)",
        "    uint16_t width, height;",
        "    uint64_t hash; // (FNV-1a of its indices, rows top down)",
        "    Background background;",
        "    uint32_t first_word, word_count; // (in words)",
        "};",
        "",
    ]
    lines.append("static const Glyph glyphs[] = {")
    start = 0
    for ch, (left, top, w, h, adv, _) in glyphs.items():
        lines.append(f"    {{U'\\x{ord(ch):x}', {left}, {top}, {w}, {h}, {adv}, {start}}}, // {ch}")
        start += w * h
    lines.append("};")
    lines.append("")
    lines.append("static const Word words[] = {")
    for p in pictures:
        for (word, (x0, y0, x1, y1), cap_top, baseline, align) in p["words"]:
            a = "Align::Left" if align == "LEFT" else "Align::Centre"
            lines.append(f"    {{{c_string(word)}, {x0}, {y0}, {x1}, {y1}, {cap_top}, {baseline}, {a}}},")
    lines.append("};")
    lines.append("")
    lines.append("static const Picture pictures[] = {")
    first = 0
    for p in pictures:
        bg = "Background::Glow" if p["background"] == "GLOW" else "Background::Plain"
        discs = " " + "  ".join(p["discs"]) + " "
        lines.append(f"    {{{c_string(discs)}, {p['width']}, {p['height']}, {p['hash']:#018x}ull, {bg}, {first}, "
                     f"{len(p['words'])}}}, // {p['name']}")
        first += len(p["words"])
    lines.append("};")
    lines.append("")
    lines.append(f"// each letter's coverage, 0 (none) to 255, its rows top down ({start} bytes)")
    lines.append("static const uint8_t coverage[] = {")
    for ch, (_, _, w, h, _, data) in glyphs.items():
        if not data:
            continue
        lines.append(f"    // {ch}")
        for row in range(h):
            lines.append("    " + ",".join(str(b) for b in data[row * w:(row + 1) * w]) + ",")
    lines.append("};")
    lines.append("")
    lines.append("} // namespace pcr::text_pictures_data")
    lines.append("")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--iso", required=True, action="append", help="a disc image (any number)")
    parser.add_argument("--font", default=FONT)
    args = parser.parse_args()

    readers = {}
    for iso_path in args.iso:
        readers.update(disc_archives(iso_path))
    characters = set()
    for _, _, buttons, hints in WORDS.values():
        for word in list(buttons.values()) + [h[0] for h in hints]:
            characters.update(word)
    glyphs = letters(args.font, characters)

    pictures, by_key = [], {}
    for disc, (archive, hints_block, buttons, hints) in WORDS.items():
        if disc not in readers:
            print(f"{disc}: no disc given for it, left out")
            continue
        tmx = readers[disc]()
        wanted = [(block, "GLOW", [word]) for block, word in buttons.items()]
        wanted.append((hints_block, "PLAIN", None))
        for block, background, words in wanted:
            width, height, indices, colours = picture(tmx, block)
            if words is None:
                placed = [hint(*h) for h in hints]
            else:
                word = words[0]
                if is_cjk(word):
                    cap_top, baseline = fitted_rows(glyphs, word, *ink_rows(colours, BUTTON))
                else:
                    cap_top, baseline = 22, 42
                placed = [(word, BUTTON, cap_top, baseline, "CENTRE")]
            h = fnv1a(indices)
            key = (width, height, h, tuple(placed))
            if key in by_key:  # (the same picture with the same words on another disc)
                by_key[key]["discs"].append(disc)
                continue
            entry = {"name": f"{TMX} block {block} ({archive})", "discs": [disc], "background": background,
                     "words": placed, "width": width, "height": height, "hash": h}
            by_key[key] = entry
            pictures.append(entry)
    glyphs = {c: g for c, g in glyphs.items() if any(c in w[0] for p in pictures for w in p["words"])}
    write_header(glyphs, pictures)
    print(f"wrote {OUT} ({len(pictures)} pictures, {len(glyphs)} letters, "
          f"{sum(g[2] * g[3] for g in glyphs.values())} bytes of coverage)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
