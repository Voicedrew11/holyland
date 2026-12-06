/* release_text.c: PC-only. The releases' font layouts (game/release_text.h). */
#include "release_text.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/disc_release.h"
#include "port/platform.h"

/* A release's layout, where it is not the USA program's. The numbers are the European program's (SLES_509.20's
   tables at 0x420BE0, 0x420C10 and 0x420C68, and its menu text drawers' half-width cells). */
typedef struct {
    const char *serial;                 /* PortDiscInfo.serial */
    int menu_half_width_first_cell;
    float message_half_width_base_t;    /* glyph_sheets[1].base_t: texel row / 512 */
    int message_advance[3];             /* font_metrics[font].advance (a full-width glyph's; half-width is half) */
    int message_glyph_width[3][2];      /* the screen width of [font][kind]'s glyph box, full and half width */
} ReleaseText;

static const ReleaseText release_texts[] = {
    {"SLES-50920", 0, 0.0f, {16, 20, 27}, {{16, 8}, {20, 10}, {27, 13}}},
};

static const ReleaseText *release_text(void) {
    const char *serial = port_disc_info()->serial;

    for (unsigned i = 0; i < sizeof(release_texts) / sizeof(release_texts[0]); i++) {
        if (serial != NULL && strcmp(serial, release_texts[i].serial) == 0) {
            return &release_texts[i];
        }
    }
    return NULL;
}

void ReleaseText_FitMessageFont(FontMetrics metrics[3], GlyphSheet sheets[3], GlyphBox boxes[3][3]) {
    const ReleaseText *text = release_text();

    if (text == NULL) {
        return;
    }
    sheets[1].base_t = text->message_half_width_base_t;
    for (int font = 0; font < 3; font++) {
        metrics[font].advance = text->message_advance[font];
        for (int kind = 0; kind < 2; kind++) {
            boxes[font][kind].right = boxes[font][kind].left + text->message_glyph_width[font][kind];
        }
    }
}

int ReleaseText_MenuHalfWidthFirstCell(void) {
    const ReleaseText *text = release_text();

    return text != NULL ? text->menu_half_width_first_cell : 0x47E;
}

int ReleaseText_FullWidthText(void) {
    return port_disc_info()->language == DISC_LANGUAGE_JAPANESE;
}

int ReleaseText_Cells(int cells, int japanese_cells) {
    return ReleaseText_FullWidthText() ? japanese_cells : cells;
}

int ReleaseText_PenX(int x, int japanese_x) {
    return ReleaseText_FullWidthText() ? japanese_x : x;
}

double ReleaseText_ShownWeightPerKilogram(void) {
    return ReleaseText_FullWidthText() ? 1.0 : 2.2046; /* (SLPS_250.57 has no 2.2046: it keeps kilograms) */
}

/* The releases whose menu words draw whole cells (SLPS_250.57's word drawer at 0x1FBF20 is the USA program's without
   the 0.009765625 it adds and takes off its u coordinates); any other release has the USA program's inset */
static const char *const whole_cell_word_releases[] = {"SLPS-25057"};

float ReleaseText_MenuWordInset(void) {
    const char *serial = port_disc_info()->serial;

    for (unsigned i = 0; i < sizeof(whole_cell_word_releases) / sizeof(whole_cell_word_releases[0]); i++) {
        if (serial != NULL && strcmp(serial, whole_cell_word_releases[i]) == 0) {
            return 0.0f;
        }
    }
    return 0.009765625f;
}

/* ---- The menus' words ---- */
#define WORD_COUNT 256 /* the words with a start: menu_word_starts' first 256 */

/* A language's words in a release's program: file offsets of its starts (WORD_COUNT of them, u16) and glyph codes
   (glyph_count u16), and the FNV-1a hash of those bytes, starts first. Found by their shape (starts from 0, rising,
   the last the glyphs' count; every word ending in 0xFFFF) and read off to match the USA table word for word. */
typedef struct {
    const char *serial;
    DiscLanguage language;
    uint32_t starts_offset;
    uint32_t glyphs_offset;
    uint32_t glyph_count;
    uint64_t hash;
} DiscWords;

static const DiscWords disc_words[] = {
    {"SLPS-25057", DISC_LANGUAGE_JAPANESE, 0x329310u, 0x328520u, 1783u, 0xDD3A72FCCF06E6B7ull},
    {"SLES-50920", DISC_LANGUAGE_ENGLISH, 0x330950u, 0x329660u, 2629u, 0xBA1FE34A5A3F0684ull},
    {"SLES-50920", DISC_LANGUAGE_FRENCH, 0x330B58u, 0x32AAF0u, 2973u, 0xB421BCCB565574F3ull},
    {"SLES-50920", DISC_LANGUAGE_GERMAN, 0x330D60u, 0x32C230u, 2959u, 0x82D0CC33584CCFA8ull},
    {"SLES-50920", DISC_LANGUAGE_ITALIAN, 0x330F68u, 0x32D950u, 2974u, 0x343F6CDF8972517Full},
    {"SLES-50920", DISC_LANGUAGE_SPANISH, 0x331170u, 0x32F090u, 2899u, 0xA832F8B93AD43904ull},
};

static uint64_t fnv1a(uint64_t h, const unsigned char *data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        h = (h ^ data[i]) * 0x100000001B3ull;
    }
    return h;
}

/* `size` bytes at `offset` of the disc's file at `path`, into out; 0 when it is not there */
static int read_disc_file(const char *path, uint32_t offset, uint32_t size, unsigned char *out) {
    uint32_t lsn, file_size, first, last;
    unsigned char *sectors;

    if (!port_disc_find(path, &lsn, &file_size) || offset > file_size || size > file_size - offset || size == 0) {
        return 0;
    }
    first = offset / DISC_SECTOR_SIZE;
    last = (offset + size - 1) / DISC_SECTOR_SIZE;
    sectors = malloc((size_t)(last - first + 1) * DISC_SECTOR_SIZE);
    if (sectors == NULL || !port_disc_read(lsn + first, last - first + 1, sectors)) {
        free(sectors);
        return 0;
    }
    memcpy(out, sectors + offset % DISC_SECTOR_SIZE, size);
    free(sectors);
    return 1;
}

void ReleaseText_UseDiscWords(unsigned short *glyphs, int glyph_capacity, unsigned short *starts, int start_count) {
    const PortDiscInfo *info = port_disc_info();
    const DiscWords *words = NULL;
    unsigned char starts_bytes[WORD_COUNT * 2];
    unsigned char *glyph_bytes;
    char path[40];

    for (unsigned i = 0; i < sizeof(disc_words) / sizeof(disc_words[0]); i++) {
        if (info->serial != NULL && strcmp(info->serial, disc_words[i].serial) == 0 &&
            info->language == (int)disc_words[i].language) {
            words = &disc_words[i];
        }
    }
    if (words == NULL || start_count < WORD_COUNT || (int)words->glyph_count > glyph_capacity) {
        return; /* (the USA disc, or a language whose words are ours) */
    }
    snprintf(path, sizeof(path), "\\%s;1", info->boot);
    glyph_bytes = malloc(words->glyph_count * 2u);
    if (glyph_bytes == NULL || !read_disc_file(path, words->starts_offset, sizeof(starts_bytes), starts_bytes) ||
        !read_disc_file(path, words->glyphs_offset, words->glyph_count * 2u, glyph_bytes) ||
        fnv1a(fnv1a(0xCBF29CE484222325ull, starts_bytes, sizeof(starts_bytes)), glyph_bytes,
              words->glyph_count * 2u) != words->hash) {
        fprintf(stderr, "[disc] the menus' words in %s are not as expected: they stay English\n", info->boot);
        free(glyph_bytes);
        return;
    }
    /* (both little-endian u16, as on the PS2) */
    memset(glyphs, 0, (size_t)glyph_capacity * 2u);
    memcpy(glyphs, glyph_bytes, words->glyph_count * 2u);
    memcpy(starts, starts_bytes, sizeof(starts_bytes));
    free(glyph_bytes);
    fprintf(stderr, "[disc] the menus' words: %s's, in %s\n", info->boot, disc_language_name(words->language));
}
