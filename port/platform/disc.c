/* The disc (port/include/port/platform.h): the user's own copy, read by sector as the drive reads it.

   A disc image (port/disc_image.h: an .iso, or a .chd) is read as it is: its sector numbers are the disc's. An extracted disc (a
   folder holding SYSTEM.CNF, DATA\ and so on) has no sector numbers, so each of its files is given a
   run of sectors of its own, in path order; the game only ever reads a file through the sector
   sceCdSearchFile gave it (KF4.DAT's members are found by their offset from its first sector), so any
   layout works.

   Every file, and every member of KF4.DAT, is listed with its first sector, so that the log can say
   what the game reads. */
#if !defined(_WIN32)
#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200809L
#endif
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
/* the 32-bit stat fails on files over 2 GB, such as the disc image */
#define stat _stat64
#else
#include <dirent.h>
#include <pthread.h>
#endif

#include "port/disc_image.h"
#include "port/disc_members.h"
#include "port/disc_release.h"
#include "port/host.h"
#include "port/iso9660.h"
#include "port/platform.h"
#include "port/profile.h"
#include "port/zones.h"

typedef struct {
    char *path;       /* ISO 9660 path without the version: "\DATA\KF4.DAT" (or KF4.DAT's "\DATA\KF4.DAT:name") */
    char *host_path;  /* an extracted disc's file on the host, else NULL */
    uint32_t lsn;
    uint32_t size;
    int is_member;    /* a KF4.DAT member: in the names, never searched or read on its own */
} DiscFile;

static DiscImage *image; /* a disc image, or NULL for a folder */
static DiscFile *files;
static int file_count;
static int file_capacity;
static uint32_t disc_sectors; /* the sectors the disc has */

/* the extracted disc's file open last, kept open for the reads that follow */
static FILE *open_host_file;
static const DiscFile *open_host_entry;

/* Archive members a mod replaces (port_disc_replace_member, port/platform/mods.c): served from memory at
   sectors past the disc's end, and KF4.DAT's table is changed as it is read so that the game finds them there */
typedef struct {
    uint32_t entry;       /* the member's row in KF4.DAT's table */
    unsigned char *data;  /* the new contents, padded with zeros to whole sectors */
    uint32_t size;
    uint32_t lsn;         /* its first sector, past the disc's end */
} Replacement;

static Replacement *replacements;
static int replacement_count;
static uint32_t archive_lsn;   /* KF4.DAT's first sector (0: not found) */
static uint32_t virtual_end;   /* the sector after the last replacement's (0: none yet) */
static void patch_archive_table(uint32_t lsn, uint32_t sectors, unsigned char *buffer);

/* the archive played from (port/include/port/disc_release.h): the game's "\DATA\KF4.DAT" and movies are read as
   its; archive.path NULL until port_disc_open has chosen */
static DiscArchive archive;
static const DiscRelease *release; /* NULL: a release not in the table */
static PortDiscInfo disc_info;
static char disc_boot[32];

static char *copy_string(const char *s) {
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);

    if (copy == NULL) {
        PORT_FATAL("out of memory");
    }
    memcpy(copy, s, n);
    return copy;
}

static void add_file(const char *path, const char *host_path, uint32_t lsn, uint32_t size, int is_member) {
    DiscFile *f;

    if (file_count == file_capacity) {
        file_capacity = file_capacity ? file_capacity * 2 : 256;
        files = realloc(files, (size_t)file_capacity * sizeof(DiscFile));
        if (files == NULL) {
            PORT_FATAL("out of memory");
        }
    }
    f = &files[file_count++];
    f->path = copy_string(path);
    f->host_path = host_path ? copy_string(host_path) : NULL;
    f->lsn = lsn;
    f->size = size;
    f->is_member = is_member;
}

/* a read from the disc: ok as port_disc_read returns it; unread, the sectors in it given as zeros because the
   image or a file of an extracted disc could not be read (not the bytes after a file's end) */
typedef struct {
    int ok;
    uint32_t unread;
} DiscRead;

static DiscRead read_image(uint32_t lsn, uint32_t sectors, void *buffer) {
    uint32_t read = disc_image_read(image, lsn, sectors, buffer);
    DiscRead result = {read > 0, sectors - read};

    return result;
}

static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* ---- A disc image ----------------------------------------------------------------------------- */
static void add_image_file(void *context, const char *path, uint32_t lsn, uint32_t size) {
    (void)context;
    add_file(path, NULL, lsn, size, 0);
}

static void open_image(const char *path) {
    FILE *file = fopen(path, "rb");
    DiscImageResult opened;

    if (file == NULL) {
        PORT_FATAL("cannot open the disc image %s", path);
    }
    opened = disc_image_open(file, &image);
    if (opened != DISC_IMAGE_OK) {
        PORT_FATAL("cannot read the disc image %s: %s", path, disc_image_result_text(opened));
    }
    switch (iso9660_list(image, &disc_sectors, add_image_file, NULL)) {
    case ISO9660_OK:
        break;
    case ISO9660_NOT_ISO:
        PORT_FATAL("%s (%s) holds no ISO 9660 disc", path, disc_image_format(image));
    case ISO9660_BAD_DIRECTORY:
        PORT_FATAL("cannot read the directories of the disc image %s", path);
    }
}

/* ---- An extracted disc ------------------------------------------------------------------------ */
static uint32_t next_folder_lsn = 0x200;

static int compare_strings(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static void upper(char *s) {
    for (; *s; s++) {
        *s = (char)toupper((unsigned char)*s);
    }
}

static void add_name(char ***names, int *n, int *capacity, const char *name) {
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return;
    }
    if (*n == *capacity) {
        *capacity = *capacity ? *capacity * 2 : 32;
        *names = realloc(*names, (size_t)*capacity * sizeof(char *));
        if (*names == NULL) {
            PORT_FATAL("out of memory");
        }
    }
    (*names)[(*n)++] = copy_string(name);
}

/* the names in a host folder, sorted (so that the layout is the same on every host) */
static char **list_folder(const char *host_dir, int *count) {
    char **names = NULL;
    int n = 0, capacity = 0;
#ifdef _WIN32
    char pattern[1024];
    WIN32_FIND_DATAA found;
    HANDLE find;

    snprintf(pattern, sizeof(pattern), "%s\\*", host_dir);
    find = FindFirstFileA(pattern, &found);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            add_name(&names, &n, &capacity, found.cFileName);
        } while (FindNextFileA(find, &found));
        FindClose(find);
    }
#else
    DIR *dir = opendir(host_dir);
    struct dirent *entry;

    if (dir != NULL) {
        while ((entry = readdir(dir)) != NULL) {
            add_name(&names, &n, &capacity, entry->d_name);
        }
        closedir(dir);
    }
#endif
    if (n > 0) {
        qsort(names, (size_t)n, sizeof(char *), compare_strings);
    }
    *count = n;
    return names;
}

static void walk_folder(const char *dir_path, const char *host_dir, int depth) {
    int count, i;
    char **names = list_folder(host_dir, &count);

    for (i = 0; i < count; i++) {
        char host_path[1024];
        char path[512];
        struct stat info;

        snprintf(host_path, sizeof(host_path), "%s/%s", host_dir, names[i]);
        snprintf(path, sizeof(path), "%s\\%s", dir_path, names[i]);
        upper(path);
        if (stat(host_path, &info) != 0) {
            /* gone since it was listed */
        } else if (S_ISDIR(info.st_mode)) {
            if (depth < 8) {
                walk_folder(path, host_path, depth + 1);
            }
        } else if ((uint64_t)info.st_size < 0xFFFFFFFFu) {
            uint32_t size = (uint32_t)info.st_size;

            add_file(path, host_path, next_folder_lsn, size, 0);
            next_folder_lsn += (size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE + 1;
        }
        free(names[i]);
    }
    free(names);
}

/* ---- KF4.DAT's members, for the log ----------------------------------------------------------- */
static void list_archive(void) {
    uint32_t lsn, size, count, i;
    unsigned char *toc;

    if (!port_disc_find("\\DATA\\KF4.DAT", &lsn, &size)) {
        return;
    }
    archive_lsn = lsn;
    toc = malloc(0x20000);
    if (toc == NULL || !port_disc_read(lsn, 0x20000 / DISC_SECTOR_SIZE, toc)) {
        free(toc);
        return;
    }
    count = le32(toc + 4);
    for (i = 0; i < count && 0x40 + (i + 1) * 0x40 <= 0x20000; i++) {
        const unsigned char *entry = toc + 0x40 + i * 0x40;
        char name[0x35];
        char path[0x60];

        memcpy(name, entry, 0x34);
        name[0x34] = 0;
        snprintf(path, sizeof(path), "KF4.DAT:%s", name);
        add_file(path, NULL, lsn + le32(entry + 0x3C) / DISC_SECTOR_SIZE, le32(entry + 0x34), 1);
    }
    free(toc);
}

static int compare_lsn(const void *a, const void *b) {
    const DiscFile *x = a, *y = b;

    if (x->lsn != y->lsn) {
        return x->lsn < y->lsn ? -1 : 1;
    }
    /* a member that starts KF4.DAT comes after the file */
    return x->is_member - y->is_member;
}

/* the disc's SYSTEM.CNF read whole (at most 4 KB) into text; its size, 0 when it has none */
static size_t read_system_cnf(char *text, size_t size) {
    unsigned char sectors[2 * DISC_SECTOR_SIZE];
    uint32_t lsn, file_size;

    if (!port_disc_find("\\SYSTEM.CNF", &lsn, &file_size) || file_size == 0 || !port_disc_read(lsn, 2, sectors)) {
        return 0;
    }
    if (file_size > size) {
        file_size = (uint32_t)size;
    }
    if (file_size > sizeof(sectors)) {
        file_size = sizeof(sectors);
    }
    memcpy(text, sectors, file_size);
    return file_size;
}

static int disc_has_file(const char *path, void *context) {
    (void)context;
    return port_disc_find(path, NULL, NULL);
}

/* Chooses the archive to play from: the one in the language asked for, else English, else the disc's first */
static int choose_archive(const char *language_code) {
    DiscArchive archives[DISC_LANGUAGE_COUNT];
    DiscLanguage wanted = DISC_LANGUAGE_ENGLISH;
    char system_cnf[4096];
    size_t size = read_system_cnf(system_cnf, sizeof(system_cnf));
    int count;

    disc_boot_of(system_cnf, size, disc_boot, sizeof(disc_boot));
    count = disc_archives_of(disc_boot, disc_has_file, NULL, archives);
    if (count == 0) {
        return 0;
    }
    if (language_code != NULL && language_code[0] != 0 && !disc_language_from_code(language_code, &wanted)) {
        fprintf(stderr, "[disc] no language \"%s\": English if the disc has it\n", language_code);
    }
    archive = disc_archive_choose(archives, count, wanted);
    release = disc_release_by_boot(disc_boot);
    disc_info.boot = disc_boot;
    disc_info.serial = release != NULL ? release->serial : "";
    disc_info.region = release != NULL ? release->region : "";
    disc_info.language = archive.language;
    disc_info.languages = 0;
    for (int i = 0; i < count; i++) {
        disc_info.languages |= 1u << archives[i].language;
    }
    return 1;
}

void port_disc_open(const char *path, const char *language) {
    struct stat info;

    if (path == NULL) {
        PORT_FATAL("no disc: give the game's disc image or extracted disc with --disc (or KF4_DISC)");
    }
    if (stat(path, &info) != 0) {
        PORT_FATAL("the disc %s does not exist", path);
    }
    if (S_ISDIR(info.st_mode)) {
        walk_folder("", path, 0);
        disc_sectors = next_folder_lsn;
    } else {
        open_image(path);
    }
    if (!port_disc_find("\\SYSTEM.CNF", NULL, NULL) || !choose_archive(language)) {
        PORT_FATAL("%s is not King's Field IV's disc (no SYSTEM.CNF, or no DATA\\KF4.DAT)", path);
    }
    list_archive();
    qsort(files, (size_t)file_count, sizeof(DiscFile), compare_lsn);
    fprintf(stderr, "[disc] %s: %s, %d files and archive members\n", path, image ? disc_image_format(image) : "folder",
            file_count);
    fprintf(stderr, "[disc] %s (%s%s%s), playing %s from %s\n", disc_boot[0] ? disc_boot : "no SYSTEM.CNF boot",
            disc_info.serial[0] ? disc_info.region : "a release Holyland does not know",
            disc_info.serial[0] ? " release " : "", disc_info.serial, disc_language_name(archive.language),
            archive.path);
}

const char *port_disc_played(void) {
    static char played[32];
    const PortDiscInfo *info = port_disc_info();

    snprintf(played, sizeof(played), "%s %s", info->serial != NULL ? info->serial : "",
             disc_language_code((DiscLanguage)info->language));
    return played;
}

const PortDiscInfo *port_disc_info(void) {
    return &disc_info;
}

int port_disc_has_member(const char *name) {
    char listed_form[0x40];
    size_t i;

    for (i = 0; name[i] != 0 && i + 1 < sizeof(listed_form); i++) {
        listed_form[i] = name[i] == '\\' ? '/' : name[i];
    }
    listed_form[i] = 0;
    return port_disc_find_member(listed_form, NULL, NULL);
}

/* Compares an ISO 9660 path with a listed one: any case, '/' or '\', the version (";1") left out. */
static int same_path(const char *wanted, const char *listed) {
    if (*wanted != '\\' && *wanted != '/') {
        listed++; /* the listed paths start with '\' */
    }
    for (;; wanted++, listed++) {
        char a = *wanted == '/' ? '\\' : (char)toupper((unsigned char)*wanted);
        char b = (char)toupper((unsigned char)*listed);

        if (a == ';' || a == 0) {
            return b == 0;
        }
        if (a != b) {
            return 0;
        }
    }
}

int port_disc_find(const char *game_path, uint32_t *lsn, uint32_t *size) {
    char path[256];
    int i;

    if (archive.path != NULL) {
        disc_archive_path(release, &archive, game_path, path, sizeof(path));
    } else {
        snprintf(path, sizeof(path), "%s", game_path);
    }
    for (i = 0; i < file_count; i++) {
        if (!files[i].is_member && same_path(path, files[i].path)) {
            if (lsn) {
                *lsn = files[i].lsn;
            }
            if (size) {
                *size = files[i].size;
            }
            return 1;
        }
    }
    return 0;
}

int port_disc_find_member(const char *name, uint32_t *lsn, uint32_t *size) {
    int i;

    for (i = 0; i < file_count; i++) {
        const char *listed = files[i].is_member ? strchr(files[i].path, ':') : NULL;
        const char *a = name, *b = listed ? listed + 1 : NULL;

        if (b == NULL) {
            continue;
        }
        while (*a && *b && toupper((unsigned char)*a) == toupper((unsigned char)*b)) {
            a++;
            b++;
        }
        if (*a == 0 && *b == 0) {
            if (lsn) {
                *lsn = files[i].lsn;
            }
            if (size) {
                *size = files[i].size;
            }
            return 1;
        }
    }
    return 0;
}

/* The listed file (not a member) holding a sector, for an extracted disc. */
static const DiscFile *host_file_at(uint32_t lsn) {
    int i;

    for (i = 0; i < file_count; i++) {
        const DiscFile *f = &files[i];
        uint32_t sectors = (f->size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;

        if (!f->is_member && lsn >= f->lsn && lsn < f->lsn + (sectors ? sectors : 1)) {
            return f;
        }
    }
    return NULL;
}

/* One reader at a time: the image is one FILE (a seek, then a read), and the sound driver reads its
   streams from the audio thread (port/audio) while the game reads from its own */
#ifdef _WIN32
static SRWLOCK read_lock = SRWLOCK_INIT;
#define READ_LOCK() AcquireSRWLockExclusive(&read_lock)
#define READ_UNLOCK() ReleaseSRWLockExclusive(&read_lock)
#else
static pthread_mutex_t read_lock = PTHREAD_MUTEX_INITIALIZER;
#define READ_LOCK() pthread_mutex_lock(&read_lock)
#define READ_UNLOCK() pthread_mutex_unlock(&read_lock)
#endif

static DiscRead disc_read(uint32_t lsn, uint32_t sectors, void *buffer);
static DiscRead disc_read_sectors(uint32_t lsn, uint32_t sectors, void *buffer);

double port_hitch_disc_ms; /* (KF4_HITCH_MS, measure) */
uint64_t port_hitch_disc_bytes;

/* (with the read lock) The first reads that gave zeros for sectors that could not be read, in the log: a damaged
   or cut-short image or a missing file, which the game would otherwise parse as zeros without a word */
static void log_unread(uint32_t lsn, uint32_t sectors, DiscRead result) {
    enum { LOGGED_MOST = 8 };
    static int logged;

    if (result.ok && result.unread == 0) {
        return;
    }
    if (logged >= LOGGED_MOST) {
        return;
    }
    logged++;
    fprintf(stderr, "[disc] sectors %u..%u: %u could not be read, given as zeros (a damaged or cut-short image?)%s\n",
            lsn, lsn + sectors - 1, result.ok ? result.unread : sectors,
            logged == LOGGED_MOST ? "; no more of these logged" : "");
}

int port_disc_read(uint32_t lsn, uint32_t sectors, void *buffer) {
    DiscRead result;
    double t0 = port_wall_seconds();
    static ZoneId zone;
    int zoned;

    if (zone == ZONE_NONE) {
        zone = port_zone_id("disc read", ZONE_WAIT); /* (any thread: the same id each time, a race to name it harmless) */
    }
    zoned = port_zone_begin(zone);
    READ_LOCK();
    result = disc_read(lsn, sectors, buffer);
    log_unread(lsn, sectors, result);
    READ_UNLOCK();
    if (zoned) {
        port_zone_end(zone);
    }
    port_hitch_disc_ms += (port_wall_seconds() - t0) * 1e3;
    port_hitch_disc_bytes += (uint64_t)sectors * 2048;
    return result.ok;
}

/* (with the read lock) sectors past the disc's end: the replaced members' (port_disc_replace_member) */
static int read_replaced(uint32_t lsn, uint32_t sectors, unsigned char *out) {
    for (; sectors > 0; sectors--, lsn++, out += DISC_SECTOR_SIZE) {
        int i;

        memset(out, 0, DISC_SECTOR_SIZE);
        for (i = 0; i < replacement_count; i++) {
            const Replacement *r = &replacements[i];
            uint32_t count = (r->size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;

            if (lsn >= r->lsn && lsn < r->lsn + count) {
                memcpy(out, r->data + (size_t)(lsn - r->lsn) * DISC_SECTOR_SIZE, DISC_SECTOR_SIZE);
                break;
            }
        }
    }
    return 1;
}

static DiscRead disc_read(uint32_t lsn, uint32_t sectors, void *buffer) {
    DiscRead result = {1, 0};

    if (lsn >= disc_sectors) {
        /* past the disc's end: the replaced members, if any */
        result.ok = lsn < virtual_end ? read_replaced(lsn, sectors, buffer) : 0;
        return result;
    }
    result = disc_read_sectors(lsn, sectors, buffer);
    if (result.ok && replacement_count > 0) {
        patch_archive_table(lsn, sectors, buffer);
    }
    return result;
}

static DiscRead disc_read_sectors(uint32_t lsn, uint32_t sectors, void *buffer) {
    unsigned char *out = buffer;
    DiscRead result = {1, 0};

    if (image != NULL) {
        return read_image(lsn, sectors, buffer);
    }
    /* an extracted disc: sector by run of one file */
    while (sectors > 0) {
        const DiscFile *f = host_file_at(lsn);
        uint32_t run;
        size_t want, got = 0;
        uint64_t in_file;

        if (f == NULL) {
            memset(out, 0, DISC_SECTOR_SIZE);
            out += DISC_SECTOR_SIZE;
            lsn++;
            sectors--;
            continue;
        }
        run = (f->size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE - (lsn - f->lsn);
        if (run > sectors) {
            run = sectors;
        }
        if (run == 0) {
            run = 1;
        }
        want = (size_t)run * DISC_SECTOR_SIZE;
        /* (the file's own bytes in the run: the rest of its last sector is zeros on the disc too) */
        in_file = (uint64_t)(lsn - f->lsn) * DISC_SECTOR_SIZE;
        in_file = f->size > in_file ? f->size - in_file : 0;
        if (in_file > want) {
            in_file = want;
        }
        if (open_host_entry != f) {
            if (open_host_file != NULL) {
                fclose(open_host_file);
            }
            open_host_file = fopen(f->host_path, "rb");
            open_host_entry = open_host_file ? f : NULL;
        }
        if (open_host_file != NULL) {
#ifdef _WIN32
            _fseeki64(open_host_file, (__int64)(lsn - f->lsn) * DISC_SECTOR_SIZE, SEEK_SET);
#else
            fseeko(open_host_file, (off_t)(lsn - f->lsn) * DISC_SECTOR_SIZE, SEEK_SET);
#endif
            got = fread(out, 1, want, open_host_file);
        }
        if (got < want) {
            memset(out + got, 0, want - got);
        }
        if (got < in_file) {
            result.unread += (uint32_t)((in_file - got + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE);
        }
        out += want;
        lsn += run;
        sectors -= run;
    }
    return result;
}

const char *port_disc_name_at(uint32_t lsn, uint32_t *first_lsn) {
    int low = 0, high = file_count - 1, found = -1;

    /* the last listed entry that starts at or before lsn */
    while (low <= high) {
        int mid = (low + high) / 2;

        if (files[mid].lsn <= lsn) {
            found = mid;
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    if (found < 0) {
        return NULL;
    }
    if (first_lsn) {
        *first_lsn = files[found].lsn;
    }
    return files[found].path;
}


static int strcasecmp_port(const char *a, const char *b) {
    for (;; a++, b++) {
        int x = toupper((unsigned char)(*a == '\\' ? '/' : *a)), y = toupper((unsigned char)(*b == '\\' ? '/' : *b));

        if (x != y || x == 0) {
            return x - y;
        }
    }
}

/* ---- Replaced archive members ------------------------------------------------------------------ */
static void put_le32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

/* Points a read copy of KF4.DAT's table (or a part of it) at the replacements: each replaced row's size and
   offset. The rows are 64 bytes on 64-byte boundaries, so a row never straddles two sectors. */
static void patch_archive_table(uint32_t lsn, uint32_t sectors, unsigned char *buffer) {
    int i;

    if (archive_lsn == 0 || lsn >= archive_lsn + 0x20000 / DISC_SECTOR_SIZE || lsn + sectors <= archive_lsn) {
        return;
    }
    for (i = 0; i < replacement_count; i++) {
        const Replacement *r = &replacements[i];
        uint32_t row = 0x40 + r->entry * 0x40;
        uint32_t sector = archive_lsn + row / DISC_SECTOR_SIZE;
        unsigned char *p;

        if (sector < lsn || sector >= lsn + sectors) {
            continue;
        }
        p = buffer + (size_t)(sector - lsn) * DISC_SECTOR_SIZE + row % DISC_SECTOR_SIZE;
        put_le32(p + 0x34, r->size);
        put_le32(p + 0x38, (r->size + DISC_SECTOR_SIZE - 1) & ~(DISC_SECTOR_SIZE - 1));
        put_le32(p + 0x3C, (r->lsn - archive_lsn) * DISC_SECTOR_SIZE);
    }
}

int port_disc_replace_member(const char *name, const void *data, uint32_t size) {
    unsigned char *toc;
    uint32_t count, entry, sectors, i;
    Replacement *r = NULL;
    int k;

    if (archive_lsn == 0 || size == 0) {
        return 0;
    }
    toc = malloc(0x20000);
    if (toc == NULL || !disc_read_sectors(archive_lsn, 0x20000 / DISC_SECTOR_SIZE, toc).ok) {
        free(toc);
        return 0;
    }
    count = le32(toc + 4);
    for (entry = 0; entry < count && 0x40 + (entry + 1) * 0x40 <= 0x20000; entry++) {
        char listed[0x35];

        memcpy(listed, toc + 0x40 + entry * 0x40, 0x34);
        listed[0x34] = 0;
        for (i = 0; listed[i] && name[i] && toupper((unsigned char)listed[i]) ==
                                            toupper((unsigned char)(name[i] == '\\' ? '/' : name[i])); i++) {
        }
        if (listed[i] == 0 && name[i] == 0) {
            break;
        }
    }
    free(toc);
    if (entry >= count || 0x40 + (entry + 1) * 0x40 > 0x20000) {
        return 0;
    }
    if (virtual_end == 0) {
        virtual_end = disc_sectors + 16;
    }
    if (size == 0 || size > 0xFFFFFFFFu - DISC_SECTOR_SIZE) {
        return 0; /* ((size + 2047) would wrap) */
    }
    sectors = (size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;
    /* the game reaches a member by its byte offset from KF4.DAT's start, a 32-bit number */
    if ((uint64_t)(virtual_end + sectors - archive_lsn) * DISC_SECTOR_SIZE > 0xFFFFFFFFu) {
        return 0;
    }
    for (k = 0; k < replacement_count; k++) {
        if (replacements[k].entry == entry) {
            r = &replacements[k];
            free(r->data);
            break;
        }
    }
    if (r == NULL) {
        Replacement *grown = realloc(replacements, (size_t)(replacement_count + 1) * sizeof(Replacement));

        if (grown == NULL) {
            PORT_FATAL("out of memory");
        }
        replacements = grown;
        r = &replacements[replacement_count++];
    }
    r->entry = entry;
    r->size = size;
    r->lsn = virtual_end;
    r->data = calloc(sectors, DISC_SECTOR_SIZE);
    if (r->data == NULL) {
        PORT_FATAL("out of memory");
    }
    memcpy(r->data, data, size);
    virtual_end += sectors + 1;
    /* the member's listing too, for port_disc_find_member and the log */
    for (k = 0; k < file_count; k++) {
        const char *listed = files[k].is_member ? strchr(files[k].path, ':') : NULL;

        if (listed != NULL && strcasecmp_port(listed + 1, name) == 0) {
            files[k].lsn = r->lsn;
            files[k].size = size;
        }
    }
    qsort(files, (size_t)file_count, sizeof(DiscFile), compare_lsn);
    return 1;
}
