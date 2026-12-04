// Holyland's own words in the game's font (port/include/port/own_text.h): a translation as the codes of the disc's
// sheets, or the English where the sheets lack one of its letters
#include "port/own_text.h"

#include <string_view>

#include "../gs/shared/jp_font_cells_data.h"

namespace {

// The European sheets' cells past ASCII's (font_sheet.cpp's set at their top): ß, ¡, the capitals from 145, the
// small letters from 167, ¿
constexpr std::u32string_view european_capitals = U"ÁÀÄÂÇÉÈÊËÍÌÏÎÑÓÒÖÔÚÙÜÛ";
constexpr std::u32string_view european_small = U"áàäâçéèêëíìïîñóòöôúùüû";

// The Japanese sheet's codes: page 0's cells from 75 (the kana, signs and kanji), page 1's from 625, and cell 72's
// full-width space (tools/jp_font_cells.py)
constexpr int japanese_menu_first = 75, japanese_second_first = 625, japanese_space = 72;

constexpr int none = -1;

// The next character of UTF-8 text at `at`, moved past it; '?' for a byte that starts none
char32_t next_character(const char *&at) {
    const auto *p = reinterpret_cast<const unsigned char *>(at);
    unsigned c = p[0];
    int length = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 0;
    if (length == 0) {
        at++;
        return U'?';
    }
    for (int k = 1; k < length; k++) {
        if ((p[k] & 0xC0) != 0x80) {
            at += k;
            return U'?';
        }
    }
    at += length;
    if (length == 1) {
        return c;
    }
    c &= 0x7Fu >> length;
    for (int k = 1; k < length; k++) {
        c = (c << 6) | (p[k] & 0x3Fu);
    }
    return c;
}

int place_in(std::u32string_view list, char32_t c) {
    size_t at = list.find(c);
    return at == std::u32string_view::npos ? none : int(at);
}

// A character's code in the font; none when the font has no cell for it
int code_of(char32_t c, OwnTextFont font) {
    if (c >= 0x20 && c < 0x7F) {
        return 0x0800 | int(c - 0x20); // (the half-width set: every release's)
    }
    if (font == OWN_TEXT_FONT_EUROPEAN) {
        switch (c) {
        case U'ß': return 0x0800 | 134;
        case U'¡': return 0x0800 | 135;
        case U'¿': return 0x0800 | 189;
        default: break;
        }
        if (int n = place_in(european_capitals, c); n != none) {
            return 0x0800 | (145 + n);
        }
        if (int n = place_in(european_small, c); n != none) {
            return 0x0800 | (167 + n);
        }
        return none;
    }
    if (font == OWN_TEXT_FONT_JAPANESE) {
        if (c == U'　') {
            return japanese_space;
        }
        if (c == 1) {
            return none; // (the tables' mark of an empty cell)
        }
        if (int n = place_in(pcr::jp_font_cells::menu_page, c); n != none) {
            return japanese_menu_first + n;
        }
        if (int n = place_in(pcr::jp_font_cells::second_page, c); n != none) {
            return japanese_second_first + n;
        }
    }
    return none;
}

bool drawable(const char *text, OwnTextFont font) {
    for (const char *at = text; *at != '\0';) {
        if (code_of(next_character(at), font) == none) {
            return false;
        }
    }
    return true;
}

} // namespace

extern "C" int own_glyphs_in(const char *english, DiscLanguage language, OwnTextFont font, unsigned short *out,
                             int room) {
    if (out == nullptr || room <= 0) {
        return 0;
    }
    const char *text = own_text_in(english, language);
    if (text == nullptr) {
        text = "";
    }
    if (!drawable(text, font)) {
        text = english != nullptr ? english : "";
    }
    int n = 0;
    for (const char *at = text; *at != '\0' && n + 1 < room;) {
        int code = code_of(next_character(at), font);
        out[n++] = (unsigned short)(code != none ? code : 0x0800 | ('?' - 0x20));
    }
    out[n] = 0xFFFF;
    return n;
}
