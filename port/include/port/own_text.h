/* Holyland's own words in the language played: what the port adds to the game's screens (the Item menu's categories,
   the Smith's costs, the extended stats over the menus), in English in the code and translated here, so that a
   player of the European or Japanese disc reads them in the disc's language (docs/port/DISCS.md, "Other text").

   A word is looked up by its English, which is also what is shown where no translation is: in English, for a
   language the table lacks, and in the game's font where the translation has a letter the disc's font lacks (the
   Japanese disc's: its kana and kanji cells are not mapped, so the game's font shows the English there). Formats
   keep the English's conversions (%d, %s, %.1f) in the same order.

   port_own_text and port_own_glyphs read the disc played (port_disc_info); the _in forms are the same for any
   language and font. Any thread; nothing kept. */
#ifndef PORT_OWN_TEXT_H
#define PORT_OWN_TEXT_H

#include "port/disc_release.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The game font's half-width letters, as a release's sheets have them (port/gs/shared/font_sheet.cpp) */
typedef enum {
    OWN_TEXT_FONT_USA,      /* ASCII from code 0x0800 (the North American and Japanese discs) */
    OWN_TEXT_FONT_EUROPEAN, /* ASCII, then ß, ¡, the accented capitals and small letters, and ¿ (SLES-50920) */
} OwnTextFont;

/* english in `language`, UTF-8; english itself when the table has no translation */
const char *own_text_in(const char *english, DiscLanguage language);

/* english in `language` as the game font's codes (0x0800 + cell), ended by 0xFFFF, at most room - 1 of them: the
   translation where `font` has all its letters, else english (a letter it lacks: '?'). The codes written. */
int own_glyphs_in(const char *english, DiscLanguage language, OwnTextFont font, unsigned short *out, int room);

/* The same, in the language played and with its disc's font */
const char *port_own_text(const char *english);
int port_own_glyphs(const char *english, unsigned short *out, int room);

#ifdef __cplusplus
}
#endif

#endif
