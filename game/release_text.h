/* release_text.h: PC-only. Where the letters lie on the font sheets of the disc's release, and how wide they are
   drawn (docs/port/DISCS.md). The game is always our build of the USA program; the European release's program put
   its Latin letters elsewhere on the sheets (the top of the sheets' second picture, not their row 460) and draws
   them 0.8 times as wide, so that the longer languages fit. Its discs need those numbers with their fonts.

   The releases are rows of release_text.c's table; a release not in it has the USA layout. One thread, the game's;
   the values are fixed once the disc is open. */
#ifndef GAME_RELEASE_TEXT_H
#define GAME_RELEASE_TEXT_H

#include "ui/message.h"

/* Changes the message font's tables (ui/message.c's font_metrics, glyph_sheets, glyph_boxes) from the USA program's
   to the release's, keeping the USA program's heights (the European program's are for 512 lines) */
void ReleaseText_FitMessageFont(FontMetrics metrics[3], GlyphSheet sheets[3], GlyphBox boxes[3][3]);

/* The first cell of the menu font's half-width letters (ui/menu_draw.c: code 0x800 + n is cell first + n,
   50 to a row): 0x47E, row 23, on the USA program's sheet */
int ReleaseText_MenuHalfWidthFirstCell(void);

/* Whether the text played is Japanese, whose program draws the menus' text by the full-width cell: its limits count
   those, a centred line is centred by them, and long texts are flowed without keeping words whole */
int ReleaseText_FullWidthText(void);

/* A menu text drawer's glyphs-a-line limit: `cells`, the USA and European programs' (half-width cells), or the
   Japanese program's own for that box */
int ReleaseText_Cells(int cells, int japanese_cells);

/* Where a menu text's pen starts across (12.4 screen units): `x`, the USA and European programs', or the Japanese
   program's own, where it moved the text (the Magic page's list and description, the Journal's centred titles) */
int ReleaseText_PenX(int x, int japanese_x);

/* What a kilogram is shown as in the release's weights (item_nam.prm's are in tenths of a kilogram): 2.2046, pounds,
   in the USA and European programs; 1.0 in the Japanese program, which shows kilograms */
double ReleaseText_ShownWeightPerKilogram(void);

/* How much of each glyph cell's sides the menus' words (ui/menu_draw.c's MenuDraw_Word) leave out, as a fraction of
   the font page: the USA and European programs draw the middle 10 texels of a 20-texel cell (0.009765625 each side,
   their letters being half width), the Japanese program the whole cell (its kana and kanji fill it) */
float ReleaseText_MenuWordInset(void);

/* The menus' words (ui/menu_draw.c's menu_word_glyphs and menu_word_starts: "Exp", "Owned", "Slash"...) in the
   language played: the USA program has them in English; the European program has a table for each of its five
   languages and the Japanese one its own, word for word in the same order. They are read from the disc's own program
   (its file named by SYSTEM.CNF) and checked against a hash before they replace ours; with any other disc, or when
   they are not as expected, ours stay. glyph_capacity: menu_word_glyphs' size; start_count: menu_word_starts'
   (the first 256 are the words' starts). */
void ReleaseText_UseDiscWords(unsigned short *glyphs, int glyph_capacity, unsigned short *starts, int start_count);

#endif
