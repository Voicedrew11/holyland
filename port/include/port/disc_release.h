/* King's Field IV's releases: which program a disc boots, which languages its data archives hold, and the disc
   paths the game's own paths ("\DATA\KF4.DAT", "\DATA\KF4OP.PSS") stand for on it. The game runs our build of the
   USA release's program whatever the disc; only the data comes from the disc (docs/port/DISCS.md).

   The releases and the archive names are tables in port/platform/disc_release.c: a new release is a new row.
   The game's disc reader (port/platform/disc.c) and the disc check (port/disc_check.hpp) both
   use this. Plain C with no state and nothing else of the port's. */
#ifndef PORT_DISC_RELEASE_H
#define PORT_DISC_RELEASE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DISC_LANGUAGE_ENGLISH,
    DISC_LANGUAGE_FRENCH,
    DISC_LANGUAGE_GERMAN,
    DISC_LANGUAGE_ITALIAN,
    DISC_LANGUAGE_SPANISH,
    DISC_LANGUAGE_JAPANESE,
    DISC_LANGUAGE_COUNT
} DiscLanguage;

/* the settings file's word for a language: "en", "fr", "de", "it", "es", "ja" */
const char *disc_language_code(DiscLanguage language);
/* the language's name in its own words, UTF-8: "English", "Français", "日本語" */
const char *disc_language_name(DiscLanguage language);
/* the language a code names (any case); 0 when it names none */
int disc_language_from_code(const char *code, DiscLanguage *language);

/* A file the game's program names that a release's disc has under another name */
typedef struct {
    const char *game_path;  /* "\IOPRP224.IMG" */
    const char *disc_path;  /* "\IOPRP242.IMG" */
} DiscRename;

/* A release known by the program its SYSTEM.CNF boots */
typedef struct {
    const char *boot;     /* SYSTEM.CNF's BOOT2 file: "SLES_509.20" */
    const char *serial;   /* the product code as printed: "SLES-50920" */
    const char *region;   /* an adjective: "European" */
    const char *title;    /* its own title: "King's Field: The Ancient City" */
    const DiscRename *renames; /* ended by a row of NULLs; NULL for none */
    unsigned languages;   /* the languages its disc holds (1u << DiscLanguage each): offered before it is added */
} DiscRelease;

/* The known releases, in the table's order: how many, and the n'th (NULL past the end) */
int disc_release_count(void);
const DiscRelease *disc_release_at(int index);

/* The program a SYSTEM.CNF's text boots ("BOOT2 = cdrom0:\SLUS_203.18;1" gives "SLUS_203.18"), upper case, into
   boot (boot_size bytes with the end); "" when it names none */
void disc_boot_of(const char *system_cnf, size_t size, char *boot, size_t boot_size);

/* the release a boot names; NULL when it is none of the table's */
const DiscRelease *disc_release_by_boot(const char *boot);

/* One data archive of a disc, in one language */
typedef struct {
    DiscLanguage language;
    const char *path;          /* "\DATA\KF4_FRA.DAT" */
    const char *movie_suffix;  /* added to the movies' names: "_F" (KF4OP_F.PSS); "" for none */
} DiscArchive;

/* Whether the disc has a file at an ISO 9660 path ("\DATA\KF4_FRA.DAT"): the caller's */
typedef int (*DiscHasFile)(const char *path, void *context);

/* The archives a disc holds, in the table's order, into archives; returns how many (0: not King's Field IV's
   data). boot is SYSTEM.CNF's (disc_boot_of; "" when unknown): a disc with the single \DATA\KF4.DAT holds the
   language of its release, or of its region's prefix for a release not in the table (SLPS, SLPM, SCPS: Japanese;
   any other: English). */
int disc_archives_of(const char *boot, DiscHasFile has_file, void *context,
                     DiscArchive archives[DISC_LANGUAGE_COUNT]);

/* The archive to play from: the one in `wanted`, else English, else the first. count is at least 1. */
DiscArchive disc_archive_choose(const DiscArchive *archives, int count, DiscLanguage wanted);

/* The disc path that a path of the game's ("\DATA\KF4OP.PSS;1") reads on a release (NULL: one not in the table) with
   this archive, into out (out_size bytes with the end): the archive for "\DATA\KF4.DAT", the language's movie for a
   movie with one ("\DATA\KF4OP_F.PSS"), the release's name for a file it renames, and any other path as given (its
   version kept). Compared in any case, '/' or '\'. */
void disc_archive_path(const DiscRelease *release, const DiscArchive *archive, const char *game_path, char *out,
                       size_t out_size);

#ifdef __cplusplus
}
#endif

#endif
