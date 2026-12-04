/* Holyland's own words in the language played: everything the port adds to what the player reads (the menu and the
   first-start setup, the notices, the automap's and the stats' words, the Item menu's categories, the Smith's costs,
   the launcher), in English in the code and translated in port/text/<language>.inc, so that a player of the European
   or Japanese disc reads them in the disc's language (docs/port/DISCS.md, "Holyland's own words").

   A word is looked up by its English, which is also what is shown where no translation is. Formats keep the
   English's conversions (%d, %s, %.1f) in the same order. tools/own_text.py finds the English in the code and checks
   that every language has all of it (the own_text test).

   The RmlUi screens (the menu, the setup, the launcher) translate their text as RmlUi reads it (ui::SystemTies'
   TranslateString): their words need no call, only a format or a sentence made of parts does (port_own_text on the
   whole format). Elsewhere (ImGui, the game's font, notices) the code asks: port_own_text("..."), or for a table
   that must be constant, OWN_WORD("..."), which only marks the English for
   tools/own_text.py and are translated where shown.

   port_own_text and port_own_glyphs read the disc played (port_disc_info); the _in forms are the same for any
   language and font. Any thread; nothing kept but the tables, built once. */
#ifndef PORT_OWN_TEXT_H
#define PORT_OWN_TEXT_H

#include "port/disc_release.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The game font's letters, as a release's sheets have them (port/gs/shared/font_sheet.cpp) */
typedef enum {
    OWN_TEXT_FONT_USA,      /* ASCII from code 0x0800 (the North American disc) */
    OWN_TEXT_FONT_EUROPEAN, /* ASCII, then ß, ¡, the accented capitals and small letters, and ¿ (SLES-50920) */
    OWN_TEXT_FONT_JAPANESE, /* ASCII from 0x0800, and the sheet's kana, kanji and signs (tools/jp_font_cells.py) */
} OwnTextFont;

/* english in `language`, UTF-8; english itself when the table has no translation */
const char *own_text_in(const char *english, DiscLanguage language);

/* english in `language` as the game font's codes, ended by 0xFFFF, at most room - 1 of them: the translation where
   `font` has all its letters, else english (a letter it lacks: '?'). The codes written. */
int own_glyphs_in(const char *english, DiscLanguage language, OwnTextFont font, unsigned short *out, int room);

/* The same, in the language played and with its disc's font */
const char *port_own_text(const char *english);
int port_own_glyphs(const char *english, unsigned short *out, int room);

/* The language Holyland's own words are shown in: the one played */
DiscLanguage port_own_language(void);

#ifdef __cplusplus
}

/* (C++'s even where a C header including this is inside extern "C") */
extern "C++" {
#include <cstdarg>
#include <string>

/* english_format in `language`, filled in as snprintf fills it in (the translation has the same conversions) */
std::string own_format(DiscLanguage language, const char *english_format, ...) __attribute__((format(printf, 2, 3)));
std::string own_vformat(DiscLanguage language, const char *english_format, va_list args);
/* The same in the language played */
std::string port_own_format(const char *english_format, ...) __attribute__((format(printf, 1, 2)));
}
#endif

/* Marks English in a table that must be constant, for tools/own_text.py; translated where it is shown. (A macro, as
   C's constant tables, some in headers C++ includes too, cannot call a function.) */
#define OWN_WORD(english) (english)

#endif
