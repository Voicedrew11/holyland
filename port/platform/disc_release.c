/* King's Field IV's releases and the archives on their discs (port/include/port/disc_release.h) */
#include "port/disc_release.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *code;
    const char *name;
} LanguageNames;

static const LanguageNames language_names[DISC_LANGUAGE_COUNT] = {
    [DISC_LANGUAGE_ENGLISH] = {"en", "English"},
    [DISC_LANGUAGE_FRENCH] = {"fr", "Fran\xC3\xA7" "ais"},
    [DISC_LANGUAGE_GERMAN] = {"de", "Deutsch"},
    [DISC_LANGUAGE_ITALIAN] = {"it", "Italiano"},
    [DISC_LANGUAGE_SPANISH] = {"es", "Espa\xC3\xB1ol"},
    [DISC_LANGUAGE_JAPANESE] = {"ja", "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E"},
};

/* the European disc's IOP image is a later one's */
static const DiscRename european_renames[] = {
    {"\\IOPRP224.IMG", "\\IOPRP242.IMG"},
    {NULL, NULL},
};

/* the releases (docs/port/DISCS.md); the USA one is the program we build */
#define LANG(l) (1u << (l))
static const DiscRelease releases[] = {
    {"SLUS_203.18", "SLUS-20318", "North American", "King's Field: The Ancient City", NULL, LANG(DISC_LANGUAGE_ENGLISH)},
    {"SLES_509.20", "SLES-50920", "European", "King's Field: The Ancient City", european_renames,
     LANG(DISC_LANGUAGE_ENGLISH) | LANG(DISC_LANGUAGE_FRENCH) | LANG(DISC_LANGUAGE_GERMAN) |
         LANG(DISC_LANGUAGE_ITALIAN) | LANG(DISC_LANGUAGE_SPANISH)},
    {"SLPS_250.57", "SLPS-25057", "Japanese", "King's Field IV", NULL, LANG(DISC_LANGUAGE_JAPANESE)},
};
#undef LANG

/* the language of a release's single \DATA\KF4.DAT */
typedef struct {
    const char *boot_prefix;
    DiscLanguage language;
} SingleArchiveLanguage;

static const SingleArchiveLanguage single_archive_languages[] = {
    {"SLPS", DISC_LANGUAGE_JAPANESE},
    {"SLPM", DISC_LANGUAGE_JAPANESE},
    {"SCPS", DISC_LANGUAGE_JAPANESE},
};

/* a disc with one archive per language (the European release) */
static const DiscArchive language_archives[] = {
    {DISC_LANGUAGE_ENGLISH, "\\DATA\\KF4_ENG.DAT", "_E"},
    {DISC_LANGUAGE_FRENCH, "\\DATA\\KF4_FRA.DAT", "_F"},
    {DISC_LANGUAGE_GERMAN, "\\DATA\\KF4_GER.DAT", "_G"},
    {DISC_LANGUAGE_ITALIAN, "\\DATA\\KF4_ITA.DAT", "_I"},
    {DISC_LANGUAGE_SPANISH, "\\DATA\\KF4_SPA.DAT", "_S"},
};

static const char single_archive[] = "\\DATA\\KF4.DAT";

/* the movies that come in each language where the archives do */
static const char *const language_movies[] = {"\\DATA\\KF4OP.PSS", "\\DATA\\KF4ED.PSS"};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

int disc_release_count(void) {
    return (int)COUNT(releases);
}

const DiscRelease *disc_release_at(int index) {
    return index >= 0 && index < (int)COUNT(releases) ? &releases[index] : NULL;
}

const char *disc_language_code(DiscLanguage language) {
    return (unsigned)language < DISC_LANGUAGE_COUNT ? language_names[language].code : "";
}

const char *disc_language_name(DiscLanguage language) {
    return (unsigned)language < DISC_LANGUAGE_COUNT ? language_names[language].name : "";
}

static int same_text(const char *a, const char *b) {
    for (; *a && *b; a++, b++) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
    }
    return *a == *b;
}

int disc_language_from_code(const char *code, DiscLanguage *language) {
    if (code == NULL) {
        return 0;
    }
    for (int i = 0; i < DISC_LANGUAGE_COUNT; i++) {
        if (same_text(code, language_names[i].code)) {
            *language = (DiscLanguage)i;
            return 1;
        }
    }
    return 0;
}

/* where `word` (upper case) is in text[from, size) in any case, or size when it is not */
static size_t find_word(const char *text, size_t size, size_t from, const char *word) {
    size_t length = strlen(word);

    for (size_t at = from; at + length <= size; at++) {
        size_t k = 0;

        while (k < length && toupper((unsigned char)text[at + k]) == word[k]) {
            k++;
        }
        if (k == length) {
            return at;
        }
    }
    return size;
}

void disc_boot_of(const char *system_cnf, size_t size, char *boot, size_t boot_size) {
    size_t at, n = 0;

    if (boot_size == 0) {
        return;
    }
    boot[0] = 0;
    at = find_word(system_cnf, size, 0, "BOOT2");
    at = at < size ? find_word(system_cnf, size, at, "CDROM0:") : size;
    if (at >= size) {
        return; /* no BOOT2 = cdrom0: */
    }
    at += strlen("CDROM0:");
    while (at < size && (system_cnf[at] == '\\' || system_cnf[at] == '/')) {
        at++;
    }
    while (at < size && system_cnf[at] != ';' && !isspace((unsigned char)system_cnf[at]) && n + 1 < boot_size) {
        boot[n++] = (char)toupper((unsigned char)system_cnf[at++]);
    }
    boot[n] = 0;
}

const DiscRelease *disc_release_by_boot(const char *boot) {
    for (size_t i = 0; i < COUNT(releases); i++) {
        if (same_text(boot, releases[i].boot)) {
            return &releases[i];
        }
    }
    return NULL;
}

static DiscLanguage single_archive_language(const char *boot) {
    for (size_t i = 0; i < COUNT(single_archive_languages); i++) {
        if (strncmp(boot, single_archive_languages[i].boot_prefix, 4) == 0) {
            return single_archive_languages[i].language;
        }
    }
    return DISC_LANGUAGE_ENGLISH;
}

int disc_archives_of(const char *boot, DiscHasFile has_file, void *context,
                     DiscArchive archives[DISC_LANGUAGE_COUNT]) {
    int count = 0;

    if (has_file(single_archive, context)) {
        archives[count++] = (DiscArchive){single_archive_language(boot), single_archive, ""};
    }
    for (size_t i = 0; i < COUNT(language_archives) && count < DISC_LANGUAGE_COUNT; i++) {
        if (has_file(language_archives[i].path, context)) {
            archives[count++] = language_archives[i];
        }
    }
    return count;
}

DiscArchive disc_archive_choose(const DiscArchive *archives, int count, DiscLanguage wanted) {
    for (int i = 0; i < count; i++) {
        if (archives[i].language == wanted) {
            return archives[i];
        }
    }
    for (int i = 0; i < count; i++) {
        if (archives[i].language == DISC_LANGUAGE_ENGLISH) {
            return archives[i];
        }
    }
    return archives[0];
}

/* Whether a path of the game's is `listed` (an ISO 9660 path without its version): any case, '/' or '\', the
   version (";1") and the leading '\' optional. */
static int same_path(const char *path, const char *listed) {
    if (*path == '\\' || *path == '/') {
        path++;
    }
    listed++; /* the tables' paths start with '\' */
    for (;; path++, listed++) {
        char a = *path == '/' ? '\\' : (char)toupper((unsigned char)*path);

        if (a == ';' || a == 0) {
            return *listed == 0;
        }
        if (a != *listed) {
            return 0;
        }
    }
}

void disc_archive_path(const DiscRelease *release, const DiscArchive *archive, const char *game_path, char *out,
                       size_t out_size) {
    const char *version = strchr(game_path, ';'); /* ";1", kept on the path it reads */

    if (out_size == 0) {
        return;
    }
    if (version == NULL) {
        version = "";
    }
    for (const DiscRename *rename = release != NULL ? release->renames : NULL; rename != NULL && rename->game_path;
         rename++) {
        if (same_path(game_path, rename->game_path)) {
            snprintf(out, out_size, "%s%s", rename->disc_path, version);
            return;
        }
    }
    if (same_path(game_path, single_archive)) {
        snprintf(out, out_size, "%s%s", archive->path, version);
        return;
    }
    if (archive->movie_suffix[0] != 0) {
        for (size_t i = 0; i < COUNT(language_movies); i++) {
            const char *movie = language_movies[i];
            const char *dot = strrchr(movie, '.');

            if (same_path(game_path, movie)) {
                snprintf(out, out_size, "%.*s%s%s%s", (int)(dot - movie), movie, archive->movie_suffix, dot, version);
                return;
            }
        }
    }
    snprintf(out, out_size, "%s", game_path);
}
