/* Arachnophobia's white skin (game/arachnophobia_skin.c): a texture table laid out as a spider's chr file has it (one
   chunk: a 32 x 32 PSMT8 picture and its 16 x 16 colour table, each behind its A+D transfer registers, all under one
   VIF DIRECT), made white with the face's runs black; and the tables it must refuse. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../game/arachnophobia_skin.h"

static int failures;

#define CHECK(condition)                                                                                       \
    do {                                                                                                       \
        if (!(condition)) {                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);                                    \
            failures++;                                                                                        \
        }                                                                                                      \
    } while (0)

#define SIDE 32
#define PICTURE_QW (SIDE * SIDE / 16)
#define COLOURS_QW (256 * 4 / 16)
/* the GIF data: per transfer an A+D tag and four registers, an IMAGE tag and the data */
#define GIF_QW (2 * (1 + 4 + 1) + PICTURE_QW + COLOURS_QW)
#define CHUNK 0x20 /* after the header and the one entry */
#define TABLE_SIZE (CHUNK + 16 + 16 + GIF_QW * 16)

static uint8_t table[TABLE_SIZE] __attribute__((aligned(16)));
static uint8_t out[TABLE_SIZE + 64] __attribute__((aligned(16)));
static size_t picture_at; /* the picture's texels in the table */
static size_t colours_at; /* its colour table's */

static void put32(size_t at, uint32_t v) {
    memcpy(table + at, &v, 4);
}

static void put64(size_t at, uint64_t v) {
    memcpy(table + at, &v, 8);
}

/* an A+D tag and BITBLTBUF, TRXPOS, TRXREG, TRXDIR for a psm picture, then the IMAGE tag; returns where its data go */
static size_t put_transfer(size_t at, uint32_t psm, uint32_t width, uint32_t height, uint32_t qwords) {
    put64(at, 4ull | (1ull << 60));
    put64(at + 8, 0xE);
    put64(at + 16, (uint64_t)psm << 56);
    put64(at + 24, 0x50);
    put64(at + 32, 0);
    put64(at + 40, 0x51);
    put64(at + 48, (uint64_t)width | ((uint64_t)height << 32));
    put64(at + 56, 0x52);
    put64(at + 64, 0);
    put64(at + 72, 0x53);
    put64(at + 80, (uint64_t)qwords | (2ull << 58));
    put64(at + 88, 0);
    return at + 96;
}

static void make_table(void) {
    int i;

    memset(table, 0, sizeof(table));
    put32(0, TABLE_SIZE);
    put32(4, 1);
    put32(16, CHUNK);
    put32(CHUNK, 0x70000000u | (1 + GIF_QW));
    put32(CHUNK + 28, 0x50000000u | GIF_QW);
    picture_at = put_transfer(CHUNK + 32, 0x13, SIDE, SIDE, PICTURE_QW);
    for (i = 0; i < SIDE * SIDE; i++) {
        table[picture_at + (size_t)i] = (uint8_t)(i * 7 + 3); /* every index in use */
    }
    colours_at = put_transfer(picture_at + PICTURE_QW * 16, 0x00, 16, 16, COLOURS_QW);
    for (i = 0; i < 256; i++) {
        table[colours_at + (size_t)i * 4] = (uint8_t)i;
        table[colours_at + (size_t)i * 4 + 1] = 0x40;
        table[colours_at + (size_t)i * 4 + 2] = 0x20;
        table[colours_at + (size_t)i * 4 + 3] = 0x88; /* brighter than 1.0: it would glow */
    }
}

static int texel(int x, int y) {
    return out[picture_at + (size_t)y * SIDE + (size_t)x];
}

/* a face: a 3 x 2 block at (4, 5), a run along row 9, and a run off the picture's right edge */
static const SkinRun runs[] = {{5, 4, 3}, {6, 4, 3}, {9, 10, 6}, {12, SIDE - 2, 5}};

static int inked(int x, int y) {
    return (y == 5 && x >= 4 && x < 7) || (y == 6 && x >= 4 && x < 7) || (y == 9 && x >= 10 && x < 16) ||
           (y == 12 && x >= SIDE - 2);
}

int main(void) {
    const SkinFace face = {0, runs, sizeof(runs) / sizeof(runs[0])};
    size_t size;
    int x;
    int y;
    int white_ok = 1;
    int texels_ok = 1;

    make_table();
    CHECK(skin_table_size(table, sizeof(table)) == TABLE_SIZE);
    CHECK(skin_table_size(table, 8) == 0);

    memset(out, 0xEE, sizeof(out));
    size = skin_build(table, sizeof(table), &face, out, sizeof(out));
    CHECK(size == TABLE_SIZE);
    CHECK(out[TABLE_SIZE] == 0xEE); /* nothing written past the copy */
    /* the headers and transfers as they were: the game sends the copy as it sent the table */
    CHECK(memcmp(out, table, picture_at) == 0);
    CHECK(memcmp(out + picture_at + PICTURE_QW * 16, table + picture_at + PICTURE_QW * 16, colours_at - picture_at - PICTURE_QW * 16) == 0);

    /* every texel white (0) but the face's, black (1); the run off the edge cut there, not carried to the next row */
    for (y = 0; y < SIDE; y++) {
        for (x = 0; x < SIDE; x++) {
            texels_ok &= texel(x, y) == (inked(x, y) ? 1 : 0);
        }
    }
    CHECK(texels_ok);
    CHECK(texel(0, 13) == 0);

    /* colour 0 white at 1.0 and opaque, colour 1 black; none brighter than 1.0 */
    for (x = 0; x < 256; x++) {
        const uint8_t *c = out + colours_at + (size_t)x * 4;
        uint8_t level = x == 1 ? SKIN_BLACK : SKIN_WHITE;

        white_ok &= c[0] == level && c[1] == level && c[2] == level && c[3] == SKIN_ALPHA;
    }
    CHECK(white_ok);
    CHECK(SKIN_WHITE <= 0x80 && SKIN_ALPHA == 0x80);

    /* a run below the picture is left out */
    {
        const SkinRun below[] = {{SIDE + 3, 0, 4}};
        const SkinFace low = {0, below, 1};

        CHECK(skin_build(table, sizeof(table), &low, out, sizeof(out)) == TABLE_SIZE);
        CHECK(texel(0, 0) == 0);
    }

    /* refused: the face's picture not in the table, too little room, a chunk past the end, a picture not indexed, a
       transfer cut short, a chunk that is not a VIF DIRECT */
    {
        const SkinFace second = {1, runs, 1};

        CHECK(skin_build(table, sizeof(table), &second, out, sizeof(out)) == 0);
        CHECK(skin_build(table, sizeof(table), &face, out, TABLE_SIZE - 16) == 0);
        CHECK(skin_build(table, TABLE_SIZE - 16, &face, out, sizeof(out)) == 0);
        put32(16, TABLE_SIZE - 16);
        CHECK(skin_build(table, sizeof(table), &face, out, sizeof(out)) == 0);
        make_table();
        table[CHUNK + 32 + 16 + 7] = 0x02; /* the picture's DPSM: PSMCT16 */
        CHECK(skin_build(table, sizeof(table), &face, out, sizeof(out)) == 0);
        make_table();
        put64(picture_at - 16, (uint64_t)(PICTURE_QW + COLOURS_QW + 100) | (2ull << 58)); /* an IMAGE past the chunk */
        CHECK(skin_build(table, sizeof(table), &face, out, sizeof(out)) == 0);
        make_table();
        put32(CHUNK + 28, 0x60000000u | GIF_QW); /* not a DIRECT */
        CHECK(skin_build(table, sizeof(table), &face, out, sizeof(out)) == 0);
    }

    if (failures != 0) {
        fprintf(stderr, "arachnophobia_skin: %d failed\n", failures);
        return 1;
    }
    printf("arachnophobia_skin: ok\n");
    return 0;
}
