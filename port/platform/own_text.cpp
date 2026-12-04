// Holyland's own words in another language (port/include/port/own_text.h): the tables of port/text/, by their
// English. Used by the game and the launcher alike: nothing here reads the disc.
#include "port/own_text.h"

#include <array>
#include <cstdarg>
#include <cstdio>
#include <string_view>
#include <unordered_map>

namespace {

struct OwnWord {
    const char *english;
    const char *text;
};

const OwnWord french[] = {
#include "../text/fr.inc"
};
const OwnWord german[] = {
#include "../text/de.inc"
};
const OwnWord italian[] = {
#include "../text/it.inc"
};
const OwnWord spanish[] = {
#include "../text/es.inc"
};
const OwnWord japanese[] = {
#include "../text/ja.inc"
};

struct Words {
    const OwnWord *first = nullptr;
    size_t count = 0;
};

template <size_t N> Words words(const OwnWord (&table)[N]) {
    return {table, N};
}

Words words_of(DiscLanguage language) {
    switch (language) {
    case DISC_LANGUAGE_FRENCH: return words(french);
    case DISC_LANGUAGE_GERMAN: return words(german);
    case DISC_LANGUAGE_ITALIAN: return words(italian);
    case DISC_LANGUAGE_SPANISH: return words(spanish);
    case DISC_LANGUAGE_JAPANESE: return words(japanese);
    case DISC_LANGUAGE_ENGLISH:
    case DISC_LANGUAGE_COUNT: break;
    }
    return {};
}

using Table = std::unordered_map<std::string_view, const char *>;

// Each language's table by its English, made the first time it is asked for (C++'s guard for a static makes that
// safe from any thread)
const Table &table_of(DiscLanguage language) {
    static const std::array<Table, DISC_LANGUAGE_COUNT> tables = [] {
        std::array<Table, DISC_LANGUAGE_COUNT> out;
        for (int l = 0; l < DISC_LANGUAGE_COUNT; l++) {
            Words table = words_of(DiscLanguage(l));
            for (size_t i = 0; i < table.count; i++) {
                out[size_t(l)].emplace(table.first[i].english, table.first[i].text);
            }
        }
        return out;
    }();
    return tables[size_t(language)];
}

} // namespace

extern "C" const char *own_text_in(const char *english, DiscLanguage language) {
    if (english == nullptr || language <= DISC_LANGUAGE_ENGLISH || language >= DISC_LANGUAGE_COUNT) {
        return english;
    }
    const Table &table = table_of(language);
    auto found = table.find(english);
    return found != table.end() ? found->second : english;
}

std::string own_vformat(DiscLanguage language, const char *english_format, va_list args) {
    const char *format = own_text_in(english_format, language);
    va_list again;
    va_copy(again, args);
    int length = std::vsnprintf(nullptr, 0, format, args);
    std::string out;
    if (length > 0) {
        out.resize(size_t(length) + 1);
        std::vsnprintf(out.data(), out.size(), format, again);
        out.resize(size_t(length));
    }
    va_end(again);
    return out;
}

std::string own_format(DiscLanguage language, const char *english_format, ...) {
    va_list args;
    va_start(args, english_format);
    std::string out = own_vformat(language, english_format, args);
    va_end(args);
    return out;
}
