/* The releases' table (port/platform/disc_release.c) and the data fixes (port/platform/disc_fixes.c): the boot a
   SYSTEM.CNF names, the archives each release's disc holds and the one chosen for a language, the paths the game's
   names read, and a fix made only from the member it names and checked against what it must make.

     disc_release_test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/disc_fixes.h"
#include "port/disc_release.h"

static int failed, checked;

static void check(const char *what, int ok) {
    checked++;
    if (!ok) {
        failed++;
        printf("FAIL %s\n", what);
    } else {
        printf("ok   %s\n", what);
    }
}

/* ---- The disc the fixes would read: none (port_disc_fixes_apply is not run here) ---- */
int port_disc_find_member(const char *name, uint32_t *lsn, uint32_t *size) {
    (void)name, (void)lsn, (void)size;
    return 0;
}
int port_disc_read(uint32_t lsn, uint32_t sectors, void *buffer) {
    (void)lsn, (void)sectors, (void)buffer;
    return 0;
}
int port_disc_replace_member(const char *name, const void *data, uint32_t size) {
    (void)name, (void)data, (void)size;
    return 0;
}
void port_event(const char *fmt, ...) {
    (void)fmt;
}

/* ---- The boot ---- */
static int boot_is(const char *system_cnf, const char *want) {
    char boot[32];
    disc_boot_of(system_cnf, strlen(system_cnf), boot, sizeof(boot));
    return strcmp(boot, want) == 0;
}

static void test_boot(void) {
    check("the USA boot", boot_is("BOOT2 = cdrom0:\\SLUS_203.18;1\r\nVER = 1.00\r\n", "SLUS_203.18"));
    check("lower case", boot_is("boot2=cdrom0:\\slus_203.18;1", "SLUS_203.18"));
    check("no BOOT2", boot_is("VER = 1.00", ""));
    check("empty", boot_is("", ""));
    check("no end", boot_is("BOOT2 = cdrom0:\\SLES_509.20", "SLES_509.20"));
    char tiny[4];
    disc_boot_of("BOOT2 = cdrom0:\\SLES_509.20;1", 30, tiny, sizeof(tiny));
    check("cut to the room", strcmp(tiny, "SLE") == 0);
    check("the three releases", disc_release_by_boot("SLUS_203.18") && disc_release_by_boot("SLES_509.20") &&
                                    disc_release_by_boot("SLPS_250.57"));
    check("an unknown one", disc_release_by_boot("SLPS_250.00") == NULL && disc_release_by_boot("") == NULL);
    check("its serial", strcmp(disc_release_by_boot("SLES_509.20")->serial, "SLES-50920") == 0);
}

/* ---- Languages ---- */
static void test_languages(void) {
    DiscLanguage l = DISC_LANGUAGE_COUNT;
    check("a code", disc_language_from_code("fr", &l) && l == DISC_LANGUAGE_FRENCH);
    check("any case", disc_language_from_code("JA", &l) && l == DISC_LANGUAGE_JAPANESE);
    check("not a code", !disc_language_from_code("xx", &l) && !disc_language_from_code("", &l) &&
                            !disc_language_from_code(NULL, &l));
    for (int i = 0; i < DISC_LANGUAGE_COUNT; i++) {
        DiscLanguage back = DISC_LANGUAGE_COUNT;
        if (!disc_language_from_code(disc_language_code((DiscLanguage)i), &back) || back != (DiscLanguage)i) {
            check("each code names its language", 0);
            return;
        }
    }
    check("each code names its language", 1);
    check("in its own words", strcmp(disc_language_name(DISC_LANGUAGE_FRENCH), "Fran\xC3\xA7" "ais") == 0);
}

/* ---- Archives ---- */
typedef struct {
    const char *const *paths;
} FakeDisc;

static int fake_has(const char *path, void *context) {
    const FakeDisc *disc = context;
    for (int i = 0; disc->paths[i] != NULL; i++) {
        if (strcmp(disc->paths[i], path) == 0) {
            return 1;
        }
    }
    return 0;
}

static void test_archives(void) {
    static const char *const us_paths[] = {"\\DATA\\KF4.DAT", NULL};
    static const char *const pal_paths[] = {"\\DATA\\KF4_ENG.DAT", "\\DATA\\KF4_FRA.DAT", "\\DATA\\KF4_GER.DAT",
                                            "\\DATA\\KF4_ITA.DAT", "\\DATA\\KF4_SPA.DAT", NULL};
    static const char *const pal_no_english[] = {"\\DATA\\KF4_GER.DAT", "\\DATA\\KF4_ITA.DAT", NULL};
    static const char *const nothing[] = {NULL};
    FakeDisc us = {us_paths}, pal = {pal_paths}, pal_partial = {pal_no_english}, empty = {nothing};
    DiscArchive archives[DISC_LANGUAGE_COUNT];
    int n;

    n = disc_archives_of("SLUS_203.18", fake_has, &us, archives);
    check("USA: English", n == 1 && archives[0].language == DISC_LANGUAGE_ENGLISH);
    n = disc_archives_of("SLPS_250.57", fake_has, &us, archives);
    check("Japanese: Japanese", n == 1 && archives[0].language == DISC_LANGUAGE_JAPANESE);
    n = disc_archives_of("SLPM_999.99", fake_has, &us, archives);
    check("an unknown Japanese one: Japanese", n == 1 && archives[0].language == DISC_LANGUAGE_JAPANESE);
    n = disc_archives_of("", fake_has, &us, archives);
    check("no boot: English", n == 1 && archives[0].language == DISC_LANGUAGE_ENGLISH);
    n = disc_archives_of("SLES_509.20", fake_has, &pal, archives);
    check("European: five", n == 5);
    check("none: not King's Field IV", disc_archives_of("SLUS_203.18", fake_has, &empty, archives) == 0);

    n = disc_archives_of("SLES_509.20", fake_has, &pal, archives);
    DiscArchive a = disc_archive_choose(archives, n, DISC_LANGUAGE_ITALIAN);
    check("the one wanted", a.language == DISC_LANGUAGE_ITALIAN && strcmp(a.path, "\\DATA\\KF4_ITA.DAT") == 0);
    a = disc_archive_choose(archives, n, DISC_LANGUAGE_JAPANESE);
    check("not there: English", a.language == DISC_LANGUAGE_ENGLISH);
    n = disc_archives_of("SLES_509.20", fake_has, &pal_partial, archives);
    a = disc_archive_choose(archives, n, DISC_LANGUAGE_FRENCH);
    check("no English either: the first", n == 2 && a.language == DISC_LANGUAGE_GERMAN);
}

static int path_is(const char *boot, const char *const *paths, DiscLanguage language, const char *game_path,
                   const char *want) {
    FakeDisc disc = {paths};
    DiscArchive archives[DISC_LANGUAGE_COUNT];
    int n = disc_archives_of(boot, fake_has, &disc, archives);
    DiscArchive archive = disc_archive_choose(archives, n, language);
    char out[64];
    disc_archive_path(disc_release_by_boot(boot), &archive, game_path, out, sizeof(out));
    if (strcmp(out, want) != 0) {
        printf("     %s gave %s\n", game_path, out);
        return 0;
    }
    return 1;
}

static void test_paths(void) {
    static const char *const us[] = {"\\DATA\\KF4.DAT", NULL};
    static const char *const pal[] = {"\\DATA\\KF4_ENG.DAT", "\\DATA\\KF4_FRA.DAT", NULL};
    check("USA: as given", path_is("SLUS_203.18", us, DISC_LANGUAGE_ENGLISH, "\\DATA\\KF4OP.PSS;1",
                                   "\\DATA\\KF4OP.PSS;1"));
    check("the archive", path_is("SLES_509.20", pal, DISC_LANGUAGE_FRENCH, "\\DATA\\KF4.DAT;1",
                                 "\\DATA\\KF4_FRA.DAT;1"));
    check("the language's movie", path_is("SLES_509.20", pal, DISC_LANGUAGE_FRENCH, "\\DATA\\KF4OP.PSS;1",
                                          "\\DATA\\KF4OP_F.PSS;1"));
    check("any case and slashes", path_is("SLES_509.20", pal, DISC_LANGUAGE_ENGLISH, "/data/kf4ed.pss",
                                          "\\DATA\\KF4ED_E.PSS"));
    check("a renamed file", path_is("SLES_509.20", pal, DISC_LANGUAGE_ENGLISH, "\\IOPRP224.IMG;1",
                                     "\\IOPRP242.IMG;1"));
    check("any other file", path_is("SLES_509.20", pal, DISC_LANGUAGE_ENGLISH, "\\MODULES\\X.IRX;1",
                                    "\\MODULES\\X.IRX;1"));
}

/* ---- Fixes ---- */
static void test_fixes(void) {
    static const unsigned char before[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    static const unsigned char after[9] = {1, 2, 9, 4, 5, 6, 7, 8, 0};
    static const unsigned char nine[] = {9}, zero[] = {0};
    const DiscFixStep steps[] = {{0, 2, NULL}, {0, 1, nine}, {3, 5, NULL}, {0, 1, zero}};
    DiscFixWiden whole = {0, 0, 0};
    DiscFix fix = {"x", disc_fix_hash(before, 8, whole), 8, disc_fix_hash(after, 9, whole), 9, whole, steps, 4};
    size_t size = 0;
    unsigned char *made = disc_fix_make(&fix, before, 8, &size);
    check("made", made != NULL && size == 9 && memcmp(made, after, 9) == 0);
    free(made);

    unsigned char other[8];
    memcpy(other, before, 8);
    other[7] ^= 1;
    check("another member: refused", disc_fix_make(&fix, other, 8, &size) == NULL);
    check("another size: refused", disc_fix_make(&fix, before, 7, &size) == NULL);

    DiscFix wrong = fix;
    wrong.output_hash ^= 1;
    check("not what it must make: refused", disc_fix_make(&wrong, before, 8, &size) == NULL);
    DiscFixStep past[] = {{4, 5, NULL}};
    DiscFix beyond = fix;
    beyond.steps = past;
    beyond.step_count = 1;
    check("a step past the member: refused", disc_fix_make(&beyond, before, 8, &size) == NULL);
    DiscFixStep long_steps[] = {{0, 8, NULL}, {0, 8, NULL}};
    DiscFix too_long = fix;
    too_long.steps = long_steps;
    too_long.step_count = 2;
    check("more than its size: refused", disc_fix_make(&too_long, before, 8, &size) == NULL);

    /* records of 6 bytes, names 2 wide made 4 wide: name 0xFF-padded, the rest moved and cut */
    static const unsigned char narrow[12] = {'a', 'b', 1, 2, 3, 4, 'c', 'd', 5, 6, 7, 8};
    static const unsigned char wide[12] = {'a', 'b', 0xFF, 0xFF, 1, 2, 'c', 'd', 0xFF, 0xFF, 5, 6};
    static const unsigned char us_wide[12] = {'A', 'B', 'C', 0, 1, 2, 'D', 'E', 'F', 0, 5, 6};
    DiscFixWiden widen = {6, 2, 4};
    const DiscFixStep copy[] = {{0, 12, NULL}};
    DiscFix named = {"n", disc_fix_hash(narrow, 12, whole), 12, disc_fix_hash(us_wide, 12, widen), 12, widen, copy, 1};
    made = disc_fix_make(&named, narrow, 12, &size);
    check("names widened, kept the disc's", made != NULL && size == 12 && memcmp(made, wide, 12) == 0);
    free(made);
    check("names left out of the hash", disc_fix_hash(wide, 12, widen) == disc_fix_hash(us_wide, 12, widen) &&
                                            disc_fix_hash(wide, 12, whole) != disc_fix_hash(us_wide, 12, whole));
}

int main(void) {
    test_boot();
    test_languages();
    test_archives();
    test_paths();
    test_fixes();
    printf("%d of %d checks failed\n", failed, checked);
    return failed != 0;
}
