/* Mods: replacement game files and text (port/include/port/mods.h). */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

#include "cJSON.h"
#include "port/mods.h"
#include "port/mods_install.h"
#include "port/controls.h"
#include "port/disc_release.h"

#ifndef MODS_TEST
#include "port/host.h"
#include "port/platform.h"
#include "port/settings.h"
#endif

#define MESSAGE_TABLE_WORDS 0x2000      /* font.txc: 0x2000 32-bit offsets, the first the table's own size */
#define MESSAGE_TEXT_ROOM 0x5FC00       /* the room font.txc has: from 0x1A0400 to the end of the 2 MB menu heap */
#define ITEM_RECORD 0x40                /* param/item_nam.prm */
#define ITEM_NAME_WORDS 23              /* the US records' name field: 0x2E bytes, then the item's numbers */
#define ITEM_COUNT 380
#define SPELL_RECORD 0x110              /* param/magic.prm */
#define SPELL_NAME_WORDS 24
#define SPELL_COUNT 256

#define MEMBER_MAX_BYTES (1u << 30)    /* a KF4.DAT member's replacement: KF4.DAT itself is under 1 GB */
#define JSON_MAX_BYTES (16u << 20)      /* mod.json, text.json */

#define CODE_LATIN 0x0800
#define CODE_NEW_LINE 0x8000
#define CODE_END 0xFFFF

/* ---- Text --------------------------------------------------------------------------------------- */

/* One UTF-8 character at *p (advancing p); 0 at the end. Bad bytes come back as themselves. */
static unsigned next_char(const unsigned char **p) {
    const unsigned char *s = *p;
    unsigned c = s[0];

    if (c == 0) {
        return 0;
    }
    if (c >= 0xE0 && c < 0xF0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        *p += 3;
        return ((c & 0x0F) << 12) | ((s[1] & 0x3Fu) << 6) | (s[2] & 0x3Fu);
    }
    if (c >= 0xC0 && c < 0xE0 && (s[1] & 0xC0) == 0x80) {
        *p += 2;
        return ((c & 0x1F) << 6) | (s[1] & 0x3Fu);
    }
    if (c >= 0xF0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
        *p += 4;
        return 0xFFFD;
    }
    *p += 1;
    return c;
}

int mods_encode_text(const char *text, uint16_t *out, int max, int *unknown) {
    const unsigned char *p = (const unsigned char *)text;
    int n = 0;

#define PUT(code)                                                                                                 \
    do {                                                                                                          \
        if (n < max) {                                                                                            \
            out[n++] = (uint16_t)(code);                                                                          \
        }                                                                                                         \
    } while (0)

    while (*p) {
        unsigned c;
        unsigned kind = 0, digit = 0;

        /* {numN} {nN} {cN}: the game's number and colour codes */
        if (*p == '{') {
            const char *s = (const char *)p + 1;
            int len = 0;

            if (strncmp(s, "num", 3) == 0) {
                kind = 0x2000, len = 3;
            } else if (*s == 'n') {
                kind = 0x1000, len = 1;
            } else if (*s == 'c') {
                kind = 0x4000, len = 1;
            }
            if (kind && s[len] >= '0' && s[len] <= '9' && s[len + 1] == '}') {
                digit = (unsigned)(s[len] - '0');
                PUT(kind | (digit << 8));
                p = (const unsigned char *)s + len + 2;
                continue;
            }
        }
        c = next_char(&p);
        if (c == '\r') {
            continue;
        }
        if (c == '\n') {
            PUT(CODE_NEW_LINE);
            continue;
        }
        switch (c) {
        case 0x2026: /* ellipsis */
            PUT(CODE_LATIN + ('.' - 0x20));
            PUT(CODE_LATIN + ('.' - 0x20));
            c = '.';
            break;
        case 0x2018: case 0x2019: case 0x00B4: c = '\''; break;
        case 0x201C: case 0x201D: c = '"'; break;
        case 0x2013: case 0x2014: case 0x2212: c = '-'; break;
        case 0x00A0: case 0x3000: c = ' '; break;
        default: break;
        }
        if (c < 0x20 || c > 0x7E) {
            if (unknown) {
                (*unknown)++;
            }
            c = '?';
        }
        PUT(CODE_LATIN + (c - 0x20));
    }
#undef PUT
    return n;
}

/* ---- font.txc ------------------------------------------------------------------------------------ */

static uint32_t get32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)v, p[1] = (unsigned char)(v >> 8), p[2] = (unsigned char)(v >> 16), p[3] = (unsigned char)(v >> 24);
}

unsigned char *mods_build_messages(const unsigned char *original, size_t size, char *const *messages, int count,
                                   size_t *out_size) {
    size_t room, used, table = MESSAGE_TABLE_WORDS * 4;
    unsigned char *out;
    int id;

    if (size < table || get32(original) != MESSAGE_TABLE_WORDS) {
        return NULL;
    }
    room = table;
    for (id = 0; id + 1 < MESSAGE_TABLE_WORDS; id++) {
        uint32_t at = get32(original + (id + 1) * 4);

        if (id < count && messages[id] != NULL) {
            room += (strlen(messages[id]) * 3 + 1) * 2; /* at most three codes a byte, and the end mark */
        } else if (at != 0 && at < size) {
            size_t end = at;

            while (end + 1 < size && (original[end] | (original[end + 1] << 8)) != CODE_END) {
                end += 2;
            }
            room += end - at + 2;
        }
    }
    out = calloc(1, room + 2);
    if (out == NULL) {
        return NULL;
    }
    put32(out, MESSAGE_TABLE_WORDS);
    used = table;
    for (id = 0; id + 1 < MESSAGE_TABLE_WORDS; id++) {
        uint32_t at = get32(original + (id + 1) * 4);
        uint16_t *codes = (uint16_t *)(out + used); /* (2-aligned: used stays even) */
        int n = 0;

        if (id < count && messages[id] != NULL) {
            n = mods_encode_text(messages[id], codes, (int)((room - used) / 2) - 1, NULL);
        } else if (at != 0 && at + 1 < size) {
            const unsigned char *s = original + at;

            while ((size_t)(s - original) + 1 < size && (s[0] | (s[1] << 8)) != CODE_END &&
                   used + (size_t)n * 2 + 4 <= room) {
                codes[n++] = (uint16_t)(s[0] | (s[1] << 8));
                s += 2;
            }
        } else {
            continue; /* unused: offset 0 */
        }
        if (used + (size_t)n * 2 + 2 > room) {
            free(out);
            return NULL;
        }
        codes[n] = CODE_END;
        put32(out + (id + 1) * 4, (uint32_t)used);
        used += (size_t)(n + 1) * 2;
    }
    *out_size = used;
    return out;
}

/* ---- Name records --------------------------------------------------------------------------------- */

void mods_put_names(unsigned char *records, size_t size, size_t record_size, int name_words, char *const *names,
                    int count, int *cut) {
    int n;

    for (n = 0; n < count && (size_t)(n + 1) * record_size <= size; n++) {
        uint16_t codes[64];
        unsigned char *r = records + (size_t)n * record_size;
        int len, i;

        if (names[n] == NULL) {
            continue;
        }
        len = mods_encode_text(names[n], codes, 64, NULL);
        if (len > name_words - 1) {
            len = name_words - 1;
            if (cut) {
                (*cut)++;
            }
        }
        for (i = 0; i < name_words; i++) {
            uint16_t code = i < len ? codes[i] : CODE_END;

            r[i * 2] = (unsigned char)code;
            r[i * 2 + 1] = (unsigned char)(code >> 8);
        }
    }
}

#ifndef MODS_TEST
/* ---- Reading the mods ------------------------------------------------------------------------------ */

static char *messages[MESSAGE_TABLE_WORDS];
static char *items[ITEM_COUNT];
static char *spells[SPELL_COUNT];
static int text_found;

/* ---- What two mods both change ------------------------------------------------------------------------

   Each game file, message and name keeps the mods that changed it, one bit a mod (its index in the mod list, under
   64); a later mod changing it again is an overlap with each of them, logged and kept for the Mods page
   (port_mods_overlaps). Written by port_mods_open on the game's thread, read on the menus' thread: behind
   overlap_lock. */
typedef struct {
    char *member;   /* its name as the first mod to replace it gave it */
    uint64_t mods;
} FileChanged;

static FileChanged *files_changed;
static int files_changed_count, files_changed_room;
static uint64_t message_mods[MESSAGE_TABLE_WORDS], item_mods[ITEM_COUNT], spell_mods[SPELL_COUNT];

#define OVERLAP_MAX 128
static pthread_mutex_t overlap_lock = PTHREAD_MUTEX_INITIALIZER;
static PortModOverlap overlaps[OVERLAP_MAX]; /* `other` the earlier mod; the record kept as the later one's */
static char overlap_later[OVERLAP_MAX][64];
static int overlap_count;

/* KF4.DAT member names as the disc compares them: either case, either slash */
static int same_member(const char *a, const char *b) {
    for (; *a && *b; a++, b++) {
        char x = *a == '\\' ? '/' : *a >= 'A' && *a <= 'Z' ? (char)(*a - 'A' + 'a') : *a;
        char y = *b == '\\' ? '/' : *b >= 'A' && *b <= 'Z' ? (char)(*b - 'A' + 'a') : *b;

        if (x != y) {
            return 0;
        }
    }
    return *a == *b;
}

static const char *mod_id_at(int index); /* (the mod list, below) */

/* The overlap of earlier with later, made if new (under overlap_lock); NULL when the list is full */
static PortModOverlap *overlap_of(int earlier, int later) {
    const char *earlier_id = mod_id_at(earlier), *later_id = mod_id_at(later);
    PortModOverlap *o;
    int i;

    for (i = 0; i < overlap_count; i++) {
        if (strcmp(overlaps[i].other, earlier_id) == 0 && strcmp(overlap_later[i], later_id) == 0) {
            return &overlaps[i];
        }
    }
    if (overlap_count == OVERLAP_MAX) {
        return NULL;
    }
    o = &overlaps[overlap_count];
    memset(o, 0, sizeof(*o));
    snprintf(o->other, sizeof(o->other), "%s", earlier_id);
    snprintf(overlap_later[overlap_count], sizeof(overlap_later[0]), "%s", later_id);
    overlap_count++;
    return o;
}

/* `mod` changed something the mods in `before` changed too: counted as a file (member) or a text (member NULL) */
static void note_overlaps(uint64_t before, int mod, const char *member) {
    int earlier;

    pthread_mutex_lock(&overlap_lock);
    for (earlier = 0; earlier < 64; earlier++) {
        PortModOverlap *o;

        if (earlier == mod || !(before >> earlier & 1) || (o = overlap_of(earlier, mod)) == NULL) {
            continue;
        }
        if (member == NULL) {
            o->texts++;
        } else {
            if (o->files++ == 0) {
                snprintf(o->example, sizeof(o->example), "%s", member);
            }
            fprintf(stderr, "[mods]   %s replaces the copy from %s, which is not used\n", member, mod_id_at(earlier));
        }
    }
    pthread_mutex_unlock(&overlap_lock);
}

/* `mod` replaced the game file `member` */
static void file_changed(const char *member, int mod) {
    int i;

    for (i = 0; i < files_changed_count; i++) {
        if (same_member(files_changed[i].member, member)) {
            note_overlaps(files_changed[i].mods, mod, member);
            files_changed[i].mods |= (uint64_t)1 << mod;
            return;
        }
    }
    if (files_changed_count == files_changed_room) {
        int room = files_changed_room ? files_changed_room * 2 : 64;
        FileChanged *grown = realloc(files_changed, (size_t)room * sizeof(*grown));

        if (grown == NULL) {
            return; /* (an overlap not noted: nothing else is lost) */
        }
        files_changed = grown;
        files_changed_room = room;
    }
    files_changed[files_changed_count].member = strdup(member);
    if (files_changed[files_changed_count].member != NULL) {
        files_changed[files_changed_count++].mods = (uint64_t)1 << mod;
    }
}

/* `mod` changed text `id` of a table whose mods are `mods` */
static void text_changed(uint64_t *mods, int mod) {
    note_overlaps(*mods, mod, NULL);
    *mods |= (uint64_t)1 << mod;
}

/* The texts `mod` changed that earlier mods changed too, logged once the mod's text is read */
static void log_text_overlaps(int mod) {
    const char *id = mod_id_at(mod);
    int i;

    pthread_mutex_lock(&overlap_lock);
    for (i = 0; i < overlap_count; i++) {
        if (overlaps[i].texts > 0 && strcmp(overlap_later[i], id) == 0) {
            fprintf(stderr, "[mods]   %d %s from %s, which %s not used\n", overlaps[i].texts,
                    overlaps[i].texts == 1 ? "message or name replaces the one" : "messages or names replace those",
                    overlaps[i].other, overlaps[i].texts == 1 ? "is" : "are");
        }
    }
    pthread_mutex_unlock(&overlap_lock);
}

int port_mods_overlaps(const char *mod_id, PortModOverlap *out, int max) {
    int i, count = 0;

    pthread_mutex_lock(&overlap_lock);
    for (i = 0; i < overlap_count && count < max; i++) {
        if (strcmp(overlap_later[i], mod_id) == 0) {
            out[count] = overlaps[i];
            out[count++].wins = 1;
        } else if (strcmp(overlaps[i].other, mod_id) == 0) {
            out[count] = overlaps[i];
            snprintf(out[count].other, sizeof(out[count].other), "%s", overlap_later[i]);
            out[count++].wins = 0;
        }
    }
    pthread_mutex_unlock(&overlap_lock);
    return count;
}

/* A mod's file whole, NUL after it; NULL when it is not a plain file (a pipe would wait for ever), cannot be read, or
   is over max_bytes */
static unsigned char *read_whole(const char *path, size_t *size, size_t max_bytes) {
    struct stat info;
    FILE *f;
    unsigned char *data = NULL;
    long length;

    if (stat(path, &info) != 0 || (info.st_mode & S_IFMT) != S_IFREG) {
        return NULL;
    }
    if ((uint64_t)info.st_size > max_bytes) {
        fprintf(stderr, "[mods]   %s is over %zu MB; left out\n", path, max_bytes >> 20);
        return NULL;
    }
    f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) == 0 && (length = ftell(f)) >= 0 && (size_t)length <= max_bytes &&
        fseek(f, 0, SEEK_SET) == 0) {
        data = malloc((size_t)length + 1);
        if (data != NULL && fread(data, 1, (size_t)length, f) != (size_t)length) {
            free(data);
            data = NULL;
        }
        if (data != NULL) {
            data[length] = 0;
            *size = (size_t)length;
        }
    }
    fclose(f);
    return data;
}

static int is_folder(const char *path) {
    struct stat info;

    return stat(path, &info) == 0 && (info.st_mode & S_IFMT) == S_IFDIR;
}

static int compare_names(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

/* The names in a folder, sorted; free each and the list */
static char **list_folder(const char *folder, int *count) {
    char **names = NULL;
    int n = 0, capacity = 0;
#ifdef _WIN32
    char pattern[1024];
    WIN32_FIND_DATAA found;
    HANDLE find;

    snprintf(pattern, sizeof(pattern), "%s\\*", folder);
    find = FindFirstFileA(pattern, &found);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            const char *name = found.cFileName;
#else
    DIR *dir = opendir(folder);
    struct dirent *entry;

    if (dir != NULL) {
        while ((entry = readdir(dir)) != NULL) {
            const char *name = entry->d_name;
#endif
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
                continue;
            }
            if (n == capacity) {
                char **grown;

                capacity = capacity ? capacity * 2 : 16;
                grown = realloc(names, (size_t)capacity * sizeof(char *));
                if (grown == NULL) {
                    break;
                }
                names = grown;
            }
            names[n] = malloc(strlen(name) + 1);
            if (names[n] != NULL) {
                strcpy(names[n++], name);
            }
#ifdef _WIN32
        } while (FindNextFileA(find, &found));
        FindClose(find);
    }
#else
        }
        closedir(dir);
    }
#endif
    if (n > 1) {
        qsort(names, (size_t)n, sizeof(char *), compare_names);
    }
    *count = n;
    return names;
}

/* files/: every file, by its path under files/ as an archive member name */
static void apply_files(const char *folder, const char *member_prefix, int depth, int mod) { /* folder: under 2 KB */
    int count, i;
    char **names = list_folder(folder, &count);

    for (i = 0; i < count; i++) {
        char path[2048], member[600];

        snprintf(path, sizeof(path), "%s/%s", folder, names[i]);
        snprintf(member, sizeof(member), "%s%s", member_prefix, names[i]);
        if (is_folder(path)) {
            if (depth < 4) {
                strncat(member, "/", sizeof(member) - strlen(member) - 1);
                apply_files(path, member, depth + 1, mod);
            }
        } else {
            size_t size = 0;
            unsigned char *data = read_whole(path, &size, MEMBER_MAX_BYTES);

            if (data == NULL || size == 0) {
                fprintf(stderr, "[mods]   cannot read %s\n", path);
            } else if (port_disc_replace_member(member, data, (uint32_t)size)) {
                fprintf(stderr, "[mods]   %s (%zu bytes)\n", member, size);
                file_changed(member, mod);
            } else {
                fprintf(stderr, "[mods]   %s is not a file of KF4.DAT; left out\n", member);
            }
            free(data);
        }
        free(names[i]);
    }
    free(names);
}

/* text.json's "messages", "items" or "spells" into table (later mods win) */
static int take_texts(const cJSON *object, char **table, uint64_t *mods, int count, int mod) {
    const cJSON *item;
    int taken = 0;

    cJSON_ArrayForEach(item, object) {
        char *end = NULL;
        /* (only plain digits: strtol would take "", " 5" and "+5") */
        long id = item->string && item->string[0] >= '0' && item->string[0] <= '9' ? strtol(item->string, &end, 10) : -1;

        if (!cJSON_IsString(item) || end == NULL || *end != 0 || id < 0 || id >= count) {
            continue;
        }
        free(table[id]);
        table[id] = malloc(strlen(item->valuestring) + 1);
        if (table[id] != NULL) {
            strcpy(table[id], item->valuestring);
            text_changed(&mods[id], mod);
            taken++;
        }
    }
    return taken;
}

static void read_text(const char *path, int mod) {
    size_t size = 0;
    unsigned char *data = read_whole(path, &size, JSON_MAX_BYTES);
    cJSON *root;

    if (data == NULL) {
        return;
    }
    root = cJSON_ParseWithLength((const char *)data, size);
    free(data);
    if (root == NULL) {
        fprintf(stderr, "[mods]   %s is not valid JSON; left out\n", path);
        return;
    }
    fprintf(stderr, "[mods]   text.json: %d messages, %d item names, %d spell names\n",
            take_texts(cJSON_GetObjectItemCaseSensitive(root, "messages"), messages, message_mods, MESSAGE_TABLE_WORDS, mod),
            take_texts(cJSON_GetObjectItemCaseSensitive(root, "items"), items, item_mods, ITEM_COUNT, mod),
            take_texts(cJSON_GetObjectItemCaseSensitive(root, "spells"), spells, spell_mods, SPELL_COUNT, mod));
    log_text_overlaps(mod);
    text_found = 1;
    cJSON_Delete(root);
}

/* A member as the disc now holds it (a mod's files/ copy if one replaced it); NULL if missing */
static unsigned char *read_member(const char *name, uint32_t *size) {
    uint32_t lsn;
    unsigned char *data;

    if (!port_disc_find_member(name, &lsn, size) || *size == 0) {
        return NULL;
    }
    data = malloc(((size_t)*size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE * DISC_SECTOR_SIZE);
    if (data != NULL && !port_disc_read(lsn, (*size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE, data)) {
        free(data);
        data = NULL;
    }
    return data;
}

static int any(char *const *table, int count) {
    int i;

    for (i = 0; i < count; i++) {
        if (table[i] != NULL) {
            return 1;
        }
    }
    return 0;
}

static void apply_names(const char *member, size_t record, int words, char *const *names, int count) {
    uint32_t size;
    unsigned char *data;
    int cut = 0;

    if (!any(names, count) || (data = read_member(member, &size)) == NULL) {
        return;
    }
    mods_put_names(data, size, record, words, names, count, &cut);
    if (cut) {
        fprintf(stderr, "[mods] %d names in %s were cut to %d characters\n", cut, member, words - 1);
    }
    port_disc_replace_member(member, data, size);
    free(data);
}

static void apply_text(void) {
    uint32_t size;
    unsigned char *original, *built;
    size_t built_size = 0;
    int id, unknown = 0;

    if (any(messages, MESSAGE_TABLE_WORDS) && (original = read_member("font.txc", &size)) != NULL) {
        for (id = 0; id < MESSAGE_TABLE_WORDS; id++) {
            uint16_t scratch[4096];

            if (messages[id] != NULL) {
                mods_encode_text(messages[id], scratch, 4096, &unknown);
            }
        }
        if (unknown) {
            fprintf(stderr, "[mods] %d characters the US font lacks were shown as '?'\n", unknown);
        }
        built = mods_build_messages(original, size, messages, MESSAGE_TABLE_WORDS, &built_size);
        if (built == NULL) {
            fprintf(stderr, "[mods] font.txc is not a message table; the messages are left out\n");
        } else if (built_size > MESSAGE_TEXT_ROOM) {
            fprintf(stderr, "[mods] the messages take %zu bytes, more than the game's %u; left out\n", built_size,
                    (unsigned)MESSAGE_TEXT_ROOM);
        } else {
            port_disc_replace_member("font.txc", built, (uint32_t)built_size);
            fprintf(stderr, "[mods] font.txc rebuilt: %zu bytes (was %u)\n", built_size, (unsigned)size);
        }
        free(built);
        free(original);
    }
    apply_names("param/item_nam.prm", ITEM_RECORD, ITEM_NAME_WORDS, items, ITEM_COUNT);
    apply_names("param/magic.prm", SPELL_RECORD, SPELL_NAME_WORDS, spells, SPELL_COUNT);
}

static char *mod_folders[64]; /* the mods applied, in order (port_mods_find) */
static int mod_folder_count;

const char *port_mods_find(const char *file) {
    static char found[2200];
    int i;

    for (i = mod_folder_count - 1; i >= 0; i--) {
        FILE *f;

        snprintf(found, sizeof(found), "%s/%s", mod_folders[i], file);
        if ((f = fopen(found, "rb")) != NULL) {
            fclose(f);
            return found;
        }
    }
    return NULL;
}

const char *port_mods_find_with(const char *file, const char *member) {
    static char found[2200];
    int i;

    for (i = mod_folder_count - 1; i >= 0; i--) {
        FILE *f;

        snprintf(found, sizeof(found), "%s/files/%s", mod_folders[i], member);
        if ((f = fopen(found, "rb")) != NULL) { /* (this mod's picture is the one in use) */
            fclose(f);
            snprintf(found, sizeof(found), "%s/%s", mod_folders[i], file);
            if ((f = fopen(found, "rb")) != NULL) {
                fclose(f);
                return found;
            }
            return NULL;
        }
    }
    return port_mods_find(file);
}

int port_mods_active(const char *name) {
    int i;

    for (i = 0; i < mod_folder_count; i++) {
        const char *base = mod_folders[i], *p;

        for (p = mod_folders[i]; *p; p++) {
            if (*p == '/' || *p == '\\') {
                base = p + 1;
            }
        }
        if (strcmp(base, name) == 0) {
            return 1;
        }
    }
    return 0;
}

/* ---- The mod list ------------------------------------------------------------------------------- */
#define MOD_MAX 64

static PortMod mod_list[MOD_MAX];
static int mod_count = -1;          /* -1: not scanned yet */
static cJSON *mod_choices;          /* settings.json's "mod_list" as read: kept for the mods not here today */

static const char *mod_id_at(int index) {
    return mod_list[index].id;
}

#if defined(_WIN32) && (defined(__x86_64__) || defined(_M_X64))
#define PLUGIN_SYSTEM "windows-x64"
#elif defined(__linux__) && defined(__x86_64__)
#define PLUGIN_SYSTEM "linux-x64"
#elif defined(__linux__) && defined(__aarch64__)
#define PLUGIN_SYSTEM "linux-arm64"
#else
#define PLUGIN_SYSTEM "other"
#endif

static void copy_string(char *out, size_t size, const cJSON *object, const char *key) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);

    if (cJSON_IsString(item)) {
        snprintf(out, size, "%s", item->valuestring);
    }
}

static int json_int(const cJSON *object, const char *key, int fallback) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);

    return cJSON_IsNumber(item) ? item->valueint : cJSON_IsBool(item) ? cJSON_IsTrue(item) : fallback;
}

static void read_setting(PortMod *mod, const cJSON *item) {
    PortModSetting *set;
    const char *type;
    const cJSON *choice;

    if (mod->setting_count >= PORT_MOD_SETTINGS || !cJSON_IsObject(item)) {
        return;
    }
    set = &mod->settings[mod->setting_count];
    memset(set, 0, sizeof(*set));
    copy_string(set->key, sizeof(set->key), item, "key");
    copy_string(set->label, sizeof(set->label), item, "label");
    copy_string(set->help, sizeof(set->help), item, "help");
    if (!set->key[0]) {
        fprintf(stderr, "[mods] %s: a setting with no \"key\", left out\n", mod->id);
        return;
    }
    if (!set->label[0]) {
        snprintf(set->label, sizeof(set->label), "%s", set->key);
    }
    type = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(item, "type"));
    set->type = type && strcmp(type, "choice") == 0 ? PORT_MOD_CHOICE
                : type && strcmp(type, "number") == 0 ? PORT_MOD_NUMBER
                                                      : PORT_MOD_TOGGLE;
    set->min = json_int(item, "min", 0);
    set->max = json_int(item, "max", set->type == PORT_MOD_TOGGLE ? 1 : 100);
    set->step = json_int(item, "step", 1);
    cJSON_ArrayForEach(choice, cJSON_GetObjectItemCaseSensitive(item, "choices")) {
        if (cJSON_IsString(choice) && set->choice_count < PORT_MOD_CHOICES) {
            snprintf(set->choices[set->choice_count++], sizeof(set->choices[0]), "%s", choice->valuestring);
        }
    }
    if (set->type == PORT_MOD_CHOICE) {
        if (set->choice_count == 0) {
            fprintf(stderr, "[mods] %s: setting %s has no choices, left out\n", mod->id, set->key);
            return;
        }
        set->min = 0;
        set->max = set->choice_count - 1;
    } else if (set->type == PORT_MOD_TOGGLE) {
        set->min = 0, set->max = 1;
    }
    if (set->step < 1) {
        set->step = 1;
    }
    if (set->max < set->min) {
        set->max = set->min;
    }
    set->fallback = json_int(item, "default", set->min);
    set->fallback = set->fallback < set->min ? set->min : set->fallback > set->max ? set->max : set->fallback;
    set->value = set->fallback;
    mod->setting_count++;
}

static int next_action = ACTION_MOD_FIRST;

static void read_key(PortMod *mod, const cJSON *item) {
    PortModKey *key;
    char id[128], binding[64] = "";
    const char *given;

    if (mod->key_count >= PORT_MOD_KEYS || !cJSON_IsObject(item)) {
        return;
    }
    key = &mod->keys[mod->key_count];
    memset(key, 0, sizeof(*key));
    copy_string(key->key, sizeof(key->key), item, "key");
    copy_string(key->label, sizeof(key->label), item, "label");
    if (!key->key[0]) {
        return;
    }
    if (!key->label[0]) {
        snprintf(key->label, sizeof(key->label), "%s", key->key);
    }
    given = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(item, "default"));
    if (given != NULL && *given) { /* "B" or "key:B", "pad:..." as settings.json has them */
        snprintf(binding, sizeof(binding), "%s%s", strchr(given, ':') ? "" : "key:", given);
    }
    key->action = -1;
    if (next_action <= ACTION_MOD_LAST) {
        key->action = next_action++;
        snprintf(id, sizeof(id), "mod.%s.%s", mod->id, key->key);
        port_controls_mod_action(key->action, id, key->label, binding[0] ? binding : NULL);
    } else {
        fprintf(stderr, "[mods] %s: no key left for %s (16 for all mods)\n", mod->id, key->key);
    }
    mod->key_count++;
}

static void read_manifest(PortMod *mod) {
    char path[1200];
    size_t size;
    unsigned char *text;
    cJSON *root;
    const cJSON *item, *plugin;

    snprintf(mod->name, sizeof(mod->name), "%s", mod->id);
    snprintf(path, sizeof(path), "%s/mod.json", mod->folder);
    text = read_whole(path, &size, JSON_MAX_BYTES);
    if (text == NULL) {
        return; /* (a data mod) */
    }
    root = cJSON_ParseWithLength((const char *)text, size);
    free(text);
    if (root == NULL) {
        fprintf(stderr, "[mods] %s: mod.json is not JSON, read as a data mod\n", mod->id);
        return;
    }
    copy_string(mod->name, sizeof(mod->name), root, "name");
    copy_string(mod->version, sizeof(mod->version), root, "version");
    copy_string(mod->author, sizeof(mod->author), root, "author");
    copy_string(mod->description, sizeof(mod->description), root, "description");
    mod->api = json_int(root, "api", 0);
    plugin = cJSON_GetObjectItemCaseSensitive(root, "plugin");
    if (cJSON_IsObject(plugin) && plugin->child != NULL) {
        const char *mine = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(plugin, PLUGIN_SYSTEM));

        mod->has_plugin = 1;
        if (mine != NULL) {
            snprintf(mod->plugin, sizeof(mod->plugin), "%s/%s", mod->folder, mine);
        }
    }
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(root, "settings")) {
        read_setting(mod, item);
    }
    cJSON_ArrayForEach(item, cJSON_GetObjectItemCaseSensitive(root, "keys")) {
        read_key(mod, item);
    }
    cJSON_Delete(root);
}

static char scanned_folder[1024]; /* the mods folder read at this start, "" none */

static void mods_folder(const char *folder, char *out, size_t size) {
    if (folder == NULL) {
        snprintf(out, size, "%s/mods", port_data_dir());
    } else {
        snprintf(out, size, "%s", folder);
    }
}

void port_mods_scan(const char *folder) {
    char path[1024];
    char **names;
    int count, i;

    mod_count = 0;
    scanned_folder[0] = 0;
    if (folder != NULL && strcmp(folder, "none") == 0) {
        return;
    }
    mods_folder(folder, path, sizeof(path));
    snprintf(scanned_folder, sizeof(scanned_folder), "%s", path);
    if (!is_folder(path)) {
        return;
    }
    port_mods_tidy(path); /* updates and removals waiting from the last run */
    names = list_folder(path, &count);
    for (i = 0; i < count; i++) {
        char mod[2048];

        snprintf(mod, sizeof(mod), "%s/%s", path, names[i]);
        if (names[i][0] != '.' && names[i][0] != '_' && is_folder(mod) && mod_count < MOD_MAX &&
            strlen(names[i]) < sizeof(mod_list[0].id)) {
            PortMod *m = &mod_list[mod_count++];

            memset(m, 0, sizeof(*m));
            snprintf(m->id, sizeof(m->id), "%s", names[i]);
            snprintf(m->folder, sizeof(m->folder), "%s", mod);
            read_manifest(m);
            m->on = !m->has_plugin; /* (a mod with code starts off) */
        }
        free(names[i]);
    }
    free(names);
    if (mod_choices != NULL) { /* (settings read before the scan) */
        port_mods_settings_read(mod_choices);
    }
}

const char *port_mods_folder(void) {
    return scanned_folder;
}

PortMod *port_mods_installed(const char *id) {
    PortMod *m = port_mods_by_id(id);

    if (m != NULL) {
        m->update_waiting = 1;
        m->removed = 0; /* (the update takes the place of the folder marked) */
        return m;
    }
    if (!scanned_folder[0] || mod_count < 0 || mod_count >= MOD_MAX || strlen(id) >= sizeof(m->id)) {
        return NULL;
    }
    m = &mod_list[mod_count++];
    memset(m, 0, sizeof(*m));
    snprintf(m->id, sizeof(m->id), "%s", id);
    snprintf(m->folder, sizeof(m->folder), "%s/%s", scanned_folder, id);
    read_manifest(m);
    m->on = 1; /* (the player chose to install it) */
    return m;
}

int port_mods_set_removed(PortMod *mod, int removed) {
    if (!port_mod_mark_removed(mod->folder, removed)) {
        fprintf(stderr, "[mods] %s: the mark to remove it could not be %s\n", mod->id, removed ? "written" : "taken away");
        return 0;
    }
    mod->removed = removed != 0;
    return 1;
}

int port_mods_count(void) {
    return mod_count < 0 ? 0 : mod_count;
}

PortMod *port_mods_get(int index) {
    return index >= 0 && index < port_mods_count() ? &mod_list[index] : NULL;
}

PortMod *port_mods_by_id(const char *id) {
    int i;

    for (i = 0; id != NULL && i < port_mods_count(); i++) {
        if (strcmp(mod_list[i].id, id) == 0) {
            return &mod_list[i];
        }
    }
    return NULL;
}

void port_mods_settings_read(const void *json) {
    const cJSON *list = json;
    int i, k;

    if (list != mod_choices) {
        cJSON_Delete(mod_choices);
        mod_choices = cJSON_IsObject(list) ? cJSON_Duplicate(list, 1) : NULL;
    }
    for (i = 0; i < port_mods_count(); i++) {
        PortMod *m = &mod_list[i];
        const cJSON *entry = cJSON_GetObjectItemCaseSensitive(mod_choices, m->id);
        const cJSON *values = cJSON_GetObjectItemCaseSensitive(entry, "settings");

        m->on = json_int(entry, "on", m->on);
        for (k = 0; k < m->setting_count; k++) {
            PortModSetting *set = &m->settings[k];
            int v = json_int(values, set->key, set->value);

            set->value = v < set->min ? set->min : v > set->max ? set->max : v;
        }
    }
}

void port_mods_settings_write(void *json) {
    cJSON *list = json;
    int i, k;

    if (mod_choices != NULL) { /* (the mods not here today keep their entries) */
        const cJSON *entry;

        cJSON_ArrayForEach(entry, mod_choices) {
            if (port_mods_by_id(entry->string) == NULL && cJSON_GetObjectItemCaseSensitive(list, entry->string) == NULL) {
                cJSON_AddItemToObject(list, entry->string, cJSON_Duplicate(entry, 1));
            }
        }
    }
    for (i = 0; i < port_mods_count(); i++) {
        PortMod *m = &mod_list[i];
        cJSON *entry = cJSON_CreateObject(), *values = cJSON_CreateObject();

        cJSON_AddBoolToObject(entry, "on", m->on);
        for (k = 0; k < m->setting_count; k++) {
            cJSON_AddNumberToObject(values, m->settings[k].key, m->settings[k].value);
        }
        cJSON_AddItemToObject(entry, "settings", values);
        cJSON_DeleteItemFromObjectCaseSensitive(list, m->id);
        cJSON_AddItemToObject(list, m->id, entry);
    }
}

void port_mods_open(const char *folder) {
    int i;

    if (mod_count < 0) {
        port_mods_scan(folder);
    }
    for (i = 0; i < port_mods_count(); i++) {
        PortMod *m = &mod_list[i];
        char part[2100];

        if (!m->on) {
            fprintf(stderr, "[mods] %s: off (the player menu's Mods page)\n", m->id);
            continue;
        }
        fprintf(stderr, "[mods] %s%s%s\n", m->id, m->version[0] ? " " : "", m->version);
        m->applied = 1;
        if (mod_folder_count < 64) {
            char *kept = strdup(m->folder);

            if (kept != NULL) {
                mod_folders[mod_folder_count++] = kept;
            }
        }
        for (int k = 0; k < m->key_count; k++) {
            port_controls_mod_action_used(m->keys[k].action, 1);
        }
        snprintf(part, sizeof(part), "%s/files", m->folder);
        if (is_folder(part)) {
            apply_files(part, "", 0, i);
        }
        snprintf(part, sizeof(part), "%s/text.json", m->folder);
        read_text(part, i);
    }
    if (text_found && port_disc_info()->language != DISC_LANGUAGE_ENGLISH) {
        /* (text.json's letters are written in the English font's codes: another language's font has others there) */
        fprintf(stderr, "[mods] text.json left out: the disc plays %s, and mods' text is English\n",
                disc_language_name((DiscLanguage)port_disc_info()->language));
    } else if (text_found) {
        apply_text();
    }
}
#endif
