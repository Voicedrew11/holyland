/* The data fixes (port/include/port/disc_fixes.h) */
#include "port/disc_fixes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/platform.h"

#include "disc_fixes_data.h"

#define FIX_COUNT (sizeof(disc_fixes) / sizeof(disc_fixes[0]))

uint64_t disc_fix_hash(const unsigned char *data, size_t size, DiscFixWiden names_left_out) {
    uint64_t h = 0xCBF29CE484222325ull;

    for (size_t i = 0; i < size; i++) {
        if (names_left_out.record != 0 && i % names_left_out.record < names_left_out.to) {
            continue;
        }
        h = (h ^ data[i]) * 0x100000001B3ull;
    }
    return h;
}

/* the member's records with their names widened (DiscFixWiden), or a copy when they need none; NULL out of memory */
static unsigned char *widened(const unsigned char *member, size_t size, DiscFixWiden widen) {
    unsigned char *out = malloc(size ? size : 1);
    uint32_t grow;

    if (out == NULL) {
        return NULL;
    }
    if (widen.record == 0 || widen.to <= widen.from || widen.to > widen.record) {
        memcpy(out, member, size);
        return out;
    }
    grow = widen.to - widen.from;
    memset(out, 0, size);
    for (size_t r = 0; (r + 1) * widen.record <= size; r++) {
        const unsigned char *in = member + r * widen.record;
        unsigned char *record = out + r * widen.record;

        memcpy(record, in, widen.from);
        memset(record + widen.from, 0xFF, grow);
        memcpy(record + widen.to, in + widen.from, widen.record - widen.to);
    }
    return out;
}

unsigned char *disc_fix_make(const DiscFix *fix, const unsigned char *member, size_t size, size_t *out_size) {
    DiscFixWiden whole = {0, 0, 0};
    unsigned char *source, *out;
    size_t at = 0;

    if (size != fix->input_size || disc_fix_hash(member, size, whole) != fix->input_hash) {
        return NULL;
    }
    source = widened(member, size, fix->widen);
    out = malloc(fix->output_size ? fix->output_size : 1);
    if (source == NULL || out == NULL) {
        free(source);
        free(out);
        return NULL;
    }
    for (int i = 0; i < fix->step_count; i++) {
        const DiscFixStep *step = &fix->steps[i];

        if (step->length > fix->output_size - at ||
            (step->data == NULL && (step->source_offset > size || step->length > size - step->source_offset))) {
            free(source);
            free(out);
            return NULL;
        }
        memcpy(out + at, step->data != NULL ? step->data : source + step->source_offset, step->length);
        at += step->length;
    }
    free(source);
    if (at != fix->output_size || disc_fix_hash(out, at, fix->widen) != fix->output_hash) {
        free(out);
        return NULL;
    }
    *out_size = at;
    return out;
}

/* the archive's member as the disc has it, in a new allocation; NULL when it has none */
static unsigned char *read_member(const char *name, uint32_t *size) {
    uint32_t lsn, sectors;
    unsigned char *data;

    if (!port_disc_find_member(name, &lsn, size)) {
        return NULL;
    }
    sectors = (*size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;
    data = malloc((size_t)sectors * DISC_SECTOR_SIZE + 1);
    if (data == NULL || !port_disc_read(lsn, sectors, data)) {
        free(data);
        return NULL;
    }
    return data;
}

void port_disc_fixes_apply(void) {
    int fixed = 0;

    /* (a member with fixes from several releases: the one whose hash the disc's member has applies; once it is
       replaced, the others' no longer match) */
    for (size_t i = 0; i < FIX_COUNT; i++) {
        const DiscFix *fix = &disc_fixes[i];
        uint32_t size;
        unsigned char *member = read_member(fix->member, &size);
        unsigned char *made;
        size_t made_size;

        if (member == NULL) {
            continue;
        }
        made = disc_fix_make(fix, member, size, &made_size);
        free(member);
        if (made == NULL) {
            continue; /* not this release's member */
        }
        if (port_disc_replace_member(fix->member, made, (uint32_t)made_size)) {
            fixed++;
            port_event("disc fix: %s made the USA release's", fix->member);
        } else {
            fprintf(stderr, "[disc] could not fix %s\n", fix->member);
        }
        free(made);
    }
    if (fixed > 0) {
        fprintf(stderr, "[disc] %d of the archive's members made the USA release's (docs/port/DISCS.md)\n", fixed);
    }
}
