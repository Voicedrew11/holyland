// Holyland's own words (port/include/port/own_text.h): a word looked up by its English in each language, the
// English where a table lacks it, formats filled in from the translation, and the game font's codes of each release
// (the European sheet's accented letters, the Japanese sheet's kana and kanji, the English when a letter is missing).
//
//   own_text_test
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "port/own_text.h"

namespace {

int failed, checked;

void check(const char *what, bool ok) {
    checked++;
    if (!ok) {
        failed++;
    }
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}

std::vector<unsigned short> glyphs(const char *english, DiscLanguage language, OwnTextFont font, int room = 64) {
    std::vector<unsigned short> out(size_t(room > 0 ? room : 1), 0x1234);
    int n = own_glyphs_in(english, language, font, out.data(), room);
    out.resize(size_t(n));
    return out;
}

unsigned short ascii(char c) {
    return (unsigned short)(0x0800 | (c - 0x20));
}

std::vector<unsigned short> ascii_codes(const char *text) {
    std::vector<unsigned short> out;
    for (const char *p = text; *p != '\0'; p++) {
        out.push_back(ascii(*p));
    }
    return out;
}

void words() {
    check("a translated word: Japanese", std::strcmp(own_text_in("Poison", DISC_LANGUAGE_JAPANESE), "毒") == 0);
    check("a translated word: German", std::strcmp(own_text_in("Shield", DISC_LANGUAGE_GERMAN), "Schild") == 0);
    const char *unknown = "Not a word of Holyland's";
    check("a word no table has: the English itself", own_text_in(unknown, DISC_LANGUAGE_FRENCH) == unknown);
    check("English: the English itself", own_text_in("Poison", DISC_LANGUAGE_ENGLISH) != nullptr &&
                                             std::strcmp(own_text_in("Poison", DISC_LANGUAGE_ENGLISH), "Poison") == 0);
    check("no text: none", own_text_in(nullptr, DISC_LANGUAGE_FRENCH) == nullptr);
    check("a language out of range: the English",
          std::strcmp(own_text_in("Poison", DiscLanguage(DISC_LANGUAGE_COUNT)), "Poison") == 0);
}

void formats() {
    check("a format filled in from the translation",
          own_format(DISC_LANGUAGE_JAPANESE, "%s %.0f s", "毒", 3.0) == std::string("毒 3秒"));
    check("a format with no translation: the English's",
          own_format(DISC_LANGUAGE_FRENCH, "%d of %s (untranslated)", 2, "x") == "2 of x (untranslated)");
    std::string long_text(3000, 'a');
    check("a format longer than any buffer", own_format(DISC_LANGUAGE_ENGLISH, "<%s>", long_text.c_str()).size() == 3002);
    check("an empty format", own_format(DISC_LANGUAGE_ENGLISH, "%s", "").empty());
}

void game_font() {
    check("North American font: ASCII from 0x0800",
          glyphs("Ab 1", DISC_LANGUAGE_ENGLISH, OWN_TEXT_FONT_USA) == ascii_codes("Ab 1"));
    // ß 134, ¡ 135, ¿ 189; É the 6th capital from 145, é the 6th small letter from 167
    std::vector<unsigned short> european = {ascii('C'), 0x0800 | (167 + 5), 0x0800 | 134, 0x0800 | 135,
                                            0x0800 | 189, 0x0800 | (145 + 5)};
    check("European font: its accented letters and signs",
          glyphs("Céß¡¿É", DISC_LANGUAGE_ENGLISH, OWN_TEXT_FONT_EUROPEAN) == european);
    std::vector<unsigned short> unknown_letter = {ascii('C'), ascii('?')};
    check("a letter the font lacks, in the English too: '?'",
          glyphs("Cé", DISC_LANGUAGE_ENGLISH, OWN_TEXT_FONT_USA) == unknown_letter);
    // あ: page 0's first kana (75); the full-width space (72); 毒 and 盾 page 0's cells 290 and 219 from 75
    std::vector<unsigned short> japanese = {75, 72, 75 + 290};
    check("Japanese font: kana, the full-width space, kanji",
          glyphs("あ　毒", DISC_LANGUAGE_ENGLISH, OWN_TEXT_FONT_JAPANESE) == japanese);
    std::vector<unsigned short> shield = {75 + 219};
    check("a translation the Japanese font can draw",
          glyphs("Shield", DISC_LANGUAGE_JAPANESE, OWN_TEXT_FONT_JAPANESE) == shield);
    check("a translation with a letter the font lacks: the English (麻痺: 麻 is not on the sheet)",
          glyphs("Paralysis", DISC_LANGUAGE_JAPANESE, OWN_TEXT_FONT_JAPANESE) == ascii_codes("Paralysis"));
    check("the European translation",
          glyphs("Shield", DISC_LANGUAGE_FRENCH, OWN_TEXT_FONT_EUROPEAN) == ascii_codes("Bouclier"));

    unsigned short out[4] = {1, 2, 3, 4};
    int n = own_glyphs_in("Bouclier", DISC_LANGUAGE_ENGLISH, OWN_TEXT_FONT_USA, out, 3);
    check("room for 3: two codes and the end", n == 2 && out[0] == ascii('B') && out[1] == ascii('o') && out[2] == 0xFFFF &&
                                                   out[3] == 4);
    check("no room: nothing written", own_glyphs_in("Shield", DISC_LANGUAGE_FRENCH, OWN_TEXT_FONT_EUROPEAN, out, 0) == 0 &&
                                          out[0] == ascii('B'));
    check("no buffer: nothing", own_glyphs_in("Shield", DISC_LANGUAGE_FRENCH, OWN_TEXT_FONT_EUROPEAN, nullptr, 8) == 0);
    n = own_glyphs_in(nullptr, DISC_LANGUAGE_FRENCH, OWN_TEXT_FONT_EUROPEAN, out, 4);
    check("no text: the end alone", n == 0 && out[0] == 0xFFFF);
    // a UTF-8 sequence cut short or a stray continuation byte: '?' each, never read past the end
    std::vector<unsigned short> broken = {ascii('?'), ascii('A')};
    check("broken UTF-8: '?'", glyphs("\xE3\x81" "A", DISC_LANGUAGE_ENGLISH, OWN_TEXT_FONT_JAPANESE) == broken);
    std::vector<unsigned short> stray = {ascii('?'), ascii('A')};
    check("a stray continuation byte: '?'", glyphs("\x81" "A", DISC_LANGUAGE_ENGLISH, OWN_TEXT_FONT_JAPANESE) == stray);
}

} // namespace

int main() {
    words();
    formats();
    game_font();
    std::printf("%d of %d checks failed\n", failed, checked);
    return failed != 0 ? 1 : 0;
}
