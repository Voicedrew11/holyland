/* The start of each pass of the game's play loop, and the state hash and dumps there (port/include/port/game_pass.h,
   docs/plans/delta-time.md stage 0). Game's thread. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define make_dir(path) _mkdir(path)
#else
#include <sys/stat.h>
#define make_dir(path) mkdir((path), 0755)
#endif

#include "port/game_pass.h"
#include "port/host.h"
#include "port/xxh64.h"
#include "port/platform.h"
#include "port/sanitize.h"

extern char port_state_data_begin[], port_state_data_end[];
extern char port_state_bss_begin[], port_state_bss_end[];

/* ---- The game's memory, in its four parts ------------------------------------------------------ */

typedef struct {
    const char *name;
    const unsigned char *start;
    size_t size;
} Part;

static int parts_of_memory(Part out[4]) {
    out[0] = (Part){"ram", ee_ram, EE_RAM_SIZE};
    out[1] = (Part){"spr", ee_scratchpad, sizeof(ee_scratchpad)};
    /* (the markers are separate objects: their distance as integers, not as a pointer difference) */
    out[2] = (Part){"data", (const unsigned char *)port_state_data_begin,
                    (size_t)((uintptr_t)port_state_data_end - (uintptr_t)port_state_data_begin)};
    out[3] = (Part){"bss", (const unsigned char *)port_state_bss_begin,
                    (size_t)((uintptr_t)port_state_bss_end - (uintptr_t)port_state_bss_begin)};
    return 4;
}

/* ---- What was asked for (read once) ------------------------------------------------------------- */

#define MAX_DUMPS 256

static struct {
    int read;
    FILE *hash;             /* KF4_STATE_HASH */
    uint32_t dumps[MAX_DUMPS]; /* KF4_STATE_DUMP's passes */
    int dump_count;
    const char *dump_dir;
    int layout_written;
} asked;

static uint32_t last_pass;

static void read_dump_list(const char *list) {
    const char *p = list;

    while (*p && asked.dump_count < MAX_DUMPS) {
        char *end;
        unsigned long n = strtoul(p, &end, 10);

        if (end == p) {
            fprintf(stderr, "[pass] KF4_STATE_DUMP: not a pass number at \"%s\"\n", p);
            return;
        }
        asked.dumps[asked.dump_count++] = (uint32_t)n;
        p = *end == ',' ? end + 1 : end;
    }
}

static void read_asked(void) {
    const char *hash = getenv("KF4_STATE_HASH");
    const char *dumps = getenv("KF4_STATE_DUMP");

    asked.read = 1;
    if (hash && *hash) {
        asked.hash = fopen(hash, "w");
        if (!asked.hash) {
            fprintf(stderr, "[pass] KF4_STATE_HASH: cannot write %s: %s\n", hash, strerror(errno));
        }
    }
    if (dumps && *dumps) {
        read_dump_list(dumps);
        asked.dump_dir = getenv("KF4_STATE_DUMP_DIR");
        if (!asked.dump_dir || !*asked.dump_dir) {
            asked.dump_dir = "state_dumps";
        }
        if (make_dir(asked.dump_dir) != 0 && errno != EEXIST) {
            fprintf(stderr, "[pass] KF4_STATE_DUMP_DIR: cannot make %s: %s\n", asked.dump_dir, strerror(errno));
            asked.dump_count = 0;
        }
    }
}

/* ---- The hash line and the dumps ---------------------------------------------------------------- */

static void write_hash_line(uint32_t pass) {
    Part parts[4];
    int n = parts_of_memory(parts);

    fprintf(asked.hash, "%u %llu", (unsigned)pass, (unsigned long long)port_vblank_count());
    for (int i = 0; i < n; i++) {
        fprintf(asked.hash, " %s=%016llx", parts[i].name,
                (unsigned long long)port_xxh64(parts[i].start, parts[i].size, 0));
    }
    fputc('\n', asked.hash);
    fflush(asked.hash);
}

static int dump_asked(uint32_t pass) {
    for (int i = 0; i < asked.dump_count; i++) {
        if (asked.dumps[i] == pass) {
            return 1;
        }
    }
    return 0;
}

static void write_layout(const Part *parts, int n) {
    char path[1024];
    FILE *f;

    snprintf(path, sizeof(path), "%s/layout.txt", asked.dump_dir);
    f = fopen(path, "w");
    if (!f) {
        fprintf(stderr, "[pass] cannot write %s: %s\n", path, strerror(errno));
        return;
    }
    /* each part: its name, its address in the program (globals: to name them from its symbols) and its size */
    for (int i = 0; i < n; i++) {
        fprintf(f, "%s 0x%llx 0x%llx\n", parts[i].name, (unsigned long long)(uintptr_t)parts[i].start,
                (unsigned long long)parts[i].size);
    }
    /* the image's EE windows: its host span and first EE address (to read an EE address in the dump) */
    {
        uintptr_t start, end;
        uint32_t ee_base;

        for (int i = 0; ee_static_window(i, &start, &end, &ee_base); i++) {
            fprintf(f, "window 0x%llx 0x%llx 0x%x\n", (unsigned long long)start, (unsigned long long)end,
                    (unsigned)ee_base);
        }
    }
    fclose(f);
}

static PORT_NO_ASAN void write_part(const char *dir, uint32_t pass, const Part *part) {
    char path[1024];
    unsigned char chunk[65536];
    FILE *f;

    snprintf(path, sizeof(path), "%s/pass_%u.%s", dir, (unsigned)pass, part->name);
    f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "[pass] cannot write %s: %s\n", path, strerror(errno));
        return;
    }
    for (size_t at = 0; at < part->size; at += sizeof(chunk)) {
        size_t n = part->size - at < sizeof(chunk) ? part->size - at : sizeof(chunk);

        port_raw_copy(chunk, part->start + at, n); /* (through a copy: the globals' redzones, with ASan) */
        if (fwrite(chunk, 1, n, f) != n) {
            fprintf(stderr, "[pass] short write to %s\n", path);
            break;
        }
    }
    if (fclose(f) != 0) {
        fprintf(stderr, "[pass] cannot close %s: %s\n", path, strerror(errno));
    }
}

static void write_dump(uint32_t pass) {
    Part parts[4];
    int n = parts_of_memory(parts);

    if (!asked.layout_written) {
        write_layout(parts, n);
        asked.layout_written = 1;
    }
    for (int i = 0; i < n; i++) {
        write_part(asked.dump_dir, pass, &parts[i]);
    }
    fprintf(stderr, "[pass] memory at pass %u written to %s\n", (unsigned)pass, asked.dump_dir);
}

/* ---- The pass ----------------------------------------------------------------------------------- */

void port_game_pass_begin(uint32_t frame_counter) {
    if (!asked.read) {
        read_asked();
        kf4_event_log_start();
    }
    last_pass = frame_counter;
    if (asked.hash) {
        write_hash_line(frame_counter);
    }
    if (asked.dump_count > 0 && dump_asked(frame_counter)) {
        write_dump(frame_counter);
    }
}

uint32_t port_game_pass(void) {
    return last_pass;
}
