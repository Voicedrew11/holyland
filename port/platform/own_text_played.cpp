// Holyland's own words in the language played, with its disc's font (port/include/port/own_text.h)
#include "port/own_text.h"

#include <cstdarg>
#include <cstring>

extern "C" {
#include "port/platform.h"
}

namespace {

OwnTextFont font_played() {
    const char *serial = port_disc_info()->serial;
    if (serial != nullptr && std::strcmp(serial, "SLES-50920") == 0) {
        return OWN_TEXT_FONT_EUROPEAN;
    }
    if (serial != nullptr && std::strcmp(serial, "SLPS-25057") == 0) {
        return OWN_TEXT_FONT_JAPANESE;
    }
    return OWN_TEXT_FONT_USA;
}

} // namespace

extern "C" DiscLanguage port_own_language(void) {
    int language = port_disc_info()->language;
    return language >= 0 && language < DISC_LANGUAGE_COUNT ? DiscLanguage(language) : DISC_LANGUAGE_ENGLISH;
}

extern "C" const char *port_own_text(const char *english) {
    return own_text_in(english, port_own_language());
}

extern "C" int port_own_glyphs(const char *english, unsigned short *out, int room) {
    return own_glyphs_in(english, port_own_language(), font_played(), out, room);
}

std::string port_own_format(const char *english_format, ...) {
    va_list args;
    va_start(args, english_format);
    std::string out = own_vformat(port_own_language(), english_format, args);
    va_end(args);
    return out;
}
