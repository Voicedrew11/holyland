/* Arachnophobia's picture (game/arachnophobia_picture.c): a texture table laid out as a spider's has it (one chunk: a
   32 x 32 PSMT8 picture and its 16 x 16 colour table, each behind its A+D transfer registers, all under one VIF
   DIRECT) given the picture, and the tables it must refuse. And its grid on the screen
   (game/arachnophobia_billboard.c). */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../game/arachnophobia_billboard.h"
#include "../game/arachnophobia_picture.h"

static int failures;

#define CHECK(condition)                                                                                       \
    do {                                                                                                       \
        if (!(condition)) {                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);                                    \
            failures++;                                                                                        \
        }                                                                                                      \
    } while (0)

#define SIDE 32
#define PICTURE_TBP 0x3540
#define COLOURS_TBP 0x3740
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

/* an A+D tag and BITBLTBUF, TRXPOS, TRXREG, TRXDIR for a psm picture at dbp, then the IMAGE tag; returns where its
   data go */
static size_t put_transfer(size_t at, uint32_t psm, uint32_t dbp, uint32_t width, uint32_t height, uint32_t qwords) {
    put64(at, 4ull | (1ull << 60));
    put64(at + 8, 0xE);
    put64(at + 16, ((uint64_t)psm << 56) | ((uint64_t)(width / 64 ? width / 64 : 1) << 48) | ((uint64_t)dbp << 32));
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
    picture_at = put_transfer(CHUNK + 32, 0x13, PICTURE_TBP, SIDE, SIDE, PICTURE_QW);
    for (i = 0; i < SIDE * SIDE; i++) {
        table[picture_at + (size_t)i] = (uint8_t)(i * 7 + 3);
    }
    colours_at = put_transfer(picture_at + PICTURE_QW * 16, 0x00, COLOURS_TBP, 16, 16, COLOURS_QW);
    for (i = 0; i < 256 * 4; i++) {
        table[colours_at + (size_t)i] = 0x77;
    }
}

/* the picture: 64 x 64, each texel its column / 2 (so a 32-wide copy has texel x = x) and colour i (i, 255 - i, 9, 0x80) */
#define PUPPY 64
static uint8_t puppy_texels[PUPPY * PUPPY];
static uint8_t puppy_colours[256 * 4];

static void make_puppy(void) {
    int i;

    for (i = 0; i < PUPPY * PUPPY; i++) {
        puppy_texels[i] = (uint8_t)((i % PUPPY) / 2 + (i / PUPPY / 2) * 32);
    }
    for (i = 0; i < 256; i++) {
        puppy_colours[i * 4] = (uint8_t)i;
        puppy_colours[i * 4 + 1] = (uint8_t)(255 - i);
        puppy_colours[i * 4 + 2] = 9;
        puppy_colours[i * 4 + 3] = 0x80;
    }
}

static void check_picture(void) {
    const IndexedPicture puppy = {PUPPY, puppy_texels, puppy_colours};
    PicturePlace place;
    size_t size;
    int x;
    int y;
    int texels_ok = 1;
    int colours_ok = 1;

    make_table();
    make_puppy();
    CHECK(picture_table_size(table, sizeof(table)) == TABLE_SIZE);
    CHECK(picture_table_size(table, 8) == 0);

    memset(out, 0xEE, sizeof(out));
    size = picture_build(table, sizeof(table), &puppy, out, sizeof(out), &place);
    CHECK(size == TABLE_SIZE);
    CHECK(out[TABLE_SIZE] == 0xEE); /* nothing written past the copy */
    /* the headers and transfers as they were: the game sends the copy as it sent the table */
    CHECK(memcmp(out, table, picture_at) == 0);
    CHECK(memcmp(out + picture_at + PICTURE_QW * 16, table + picture_at + PICTURE_QW * 16,
                 colours_at - picture_at - PICTURE_QW * 16) == 0);
    CHECK(place.tbp == PICTURE_TBP && place.cbp == COLOURS_TBP && place.width == SIDE && place.height == SIDE);

    /* the picture scaled to the 32 x 32, nearest texel */
    for (y = 0; y < SIDE; y++) {
        for (x = 0; x < SIDE; x++) {
            texels_ok &= out[picture_at + (size_t)y * SIDE + (size_t)x] == (uint8_t)(x + y * 32);
        }
    }
    CHECK(texels_ok);

    /* the colours stored as the GS keeps a 16 x 16 table: entries 8-15 and 16-23 of each 32 swapped */
    for (x = 0; x < 256; x++) {
        int stored = (x & ~0x18) | ((x & 8) << 1) | ((x & 0x10) >> 1);
        const uint8_t *c = out + colours_at + (size_t)stored * 4;

        colours_ok &= c[0] == (uint8_t)x && c[1] == (uint8_t)(255 - x) && c[2] == 9 && c[3] == 0x80;
    }
    CHECK(colours_ok);
    CHECK(out[colours_at + 8 * 4] == 16 && out[colours_at + 16 * 4] == 8);

    /* TEX0: the picture's place, PSMT8, 2^5 square, the colours' alpha, modulated, its colour table loaded */
    {
        uint64_t tex0 = picture_tex0(&place);

        CHECK((tex0 & 0x3FFF) == PICTURE_TBP);
        CHECK(((tex0 >> 20) & 0x3F) == 0x13);
        CHECK(((tex0 >> 26) & 0xF) == 5 && ((tex0 >> 30) & 0xF) == 5);
        CHECK(((tex0 >> 34) & 1) == 1 && ((tex0 >> 35) & 3) == 0);
        CHECK(((tex0 >> 37) & 0x3FFF) == COLOURS_TBP);
        CHECK(((tex0 >> 61) & 7) == 1);
    }

    /* refused: too little room, a chunk past the end, no PSMT8 picture, a picture not at the top left, an IMAGE past the
       chunk, a chunk that is not a VIF DIRECT, no colour table after the picture */
    CHECK(picture_build(table, sizeof(table), &puppy, out, TABLE_SIZE - 16, &place) == 0);
    CHECK(place.tbp == 0);
    CHECK(picture_build(table, TABLE_SIZE - 16, &puppy, out, sizeof(out), &place) == 0);
    put32(16, TABLE_SIZE - 16);
    CHECK(picture_build(table, sizeof(table), &puppy, out, sizeof(out), &place) == 0);
    make_table();
    table[CHUNK + 32 + 16 + 7] = 0x14; /* the picture's DPSM: PSMT4 */
    CHECK(picture_build(table, sizeof(table), &puppy, out, sizeof(out), &place) == 0);
    make_table();
    put64(CHUNK + 32 + 32, 4ull << 32); /* TRXPOS: the picture 4 texels in */
    CHECK(picture_build(table, sizeof(table), &puppy, out, sizeof(out), &place) == 0);
    make_table();
    put64(picture_at - 16, (uint64_t)(PICTURE_QW + COLOURS_QW + 100) | (2ull << 58));
    CHECK(picture_build(table, sizeof(table), &puppy, out, sizeof(out), &place) == 0);
    make_table();
    put32(CHUNK + 28, 0x60000000u | GIF_QW); /* not a DIRECT */
    CHECK(picture_build(table, sizeof(table), &puppy, out, sizeof(out), &place) == 0);
    make_table();
    put64(colours_at - 96 + 48, 8ull | (8ull << 32)); /* the colour table 8 x 8: not 256 colours */
    CHECK(picture_build(table, sizeof(table), &puppy, out, sizeof(out), &place) == 0);
}

/* ---- The rectangle ---------------------------------------------------------------------------------------------------- */

/* sceVu0ViewScreenMatrix(m, scrz 512, ax 1, ay 1, cx 2048, cy 2048, zmin 1, zmax 1048560, nearz 1, farz 65535): the
   screen's x = 2048 + 512 x / z, its y the same, its z = cz + az / z, w = z */
static void view_screen(float m[16]) {
    const float zmin = 1.0f, zmax = 1048560.0f, nearz = 1.0f, farz = 65535.0f;
    float az = farz * nearz * (zmin - zmax) / (farz - nearz);
    float cz = (-zmin * nearz + zmax * farz) / (farz - nearz);

    memset(m, 0, 16 * sizeof(float));
    m[0] = 512.0f;
    m[5] = 512.0f;
    m[8] = 2048.0f; /* (the third column: x, y, z and w by the view's z) */
    m[9] = 2048.0f;
    m[10] = cz;
    m[11] = 1.0f;
    m[14] = az;
}

/* the camera at (0, 0, -1000) looking along +z: world to view is a translation */
static void world_view(float m[16]) {
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
    m[14] = 1000.0f;
}

/* a = b * c, sceVu0's way */
static void multiply(float a[16], const float b[16], const float c[16]) {
    int col;
    int row;

    for (col = 0; col < 4; col++) {
        for (row = 0; row < 4; row++) {
            a[col * 4 + row] = b[row] * c[col * 4] + b[4 + row] * c[col * 4 + 1] + b[8 + row] * c[col * 4 + 2] +
                               b[12 + row] * c[col * 4 + 3];
        }
    }
}

static void check_grid(void) {
    float vs[16];
    float wv[16];
    float ws[16];
    const float fog[4] = {0, 0, -50.0f, 500000.0f};
    const float centre[3] = {0, 0, 1000.0f}; /* 2000 in front of the eye */
    BillboardPoint g[BILLBOARD_POINTS];
    const BillboardPoint *mid;
    const BillboardPoint *left;
    const BillboardPoint *right;
    const BillboardPoint *top;
    const BillboardPoint *bottom;

    view_screen(vs);
    world_view(wv);
    multiply(ws, vs, wv);

    CHECK(BILLBOARD_SIDE == 3);
    CHECK(billboard_grid(ws, vs, centre, 100.0f, 200.0f, fog, g));
    mid = &g[4];
    left = &g[3];
    right = &g[5];
    top = &g[1];
    bottom = &g[7];
    /* the middle at the screen's centre, Z as VU1's (cz + az / w), the fog -50 + 500000 / 2000 = 200 */
    CHECK(mid->x == 2048 * 16 && mid->y == 2048 * 16);
    CHECK(fabsf((float)mid->z - (vs[10] + vs[14] / 2000.0f)) <= 1.0f);
    CHECK(mid->fog == 200);
    /* 100 across at 2000: 512 * 100 / 2000 = 25.6 pixels each way */
    CHECK(left->x == (int32_t)((2048.0f - 25.6f) * 16.0f) && right->x == (int32_t)((2048.0f + 25.6f) * 16.0f));
    CHECK(left->y == mid->y && left->z == mid->z);
    /* the top above (smaller y) and further away (leaned back: its Z, cz + az / w with az < 0, larger), the bottom
       below and nearer; each by its own depth: 200 up at 2050 */
    CHECK(top->y == (int32_t)((2048.0f - 512.0f * 200.0f / 2050.0f) * 16.0f));
    CHECK(bottom->y > mid->y && top->z > mid->z + 1 && bottom->z < mid->z - 1);
    CHECK(top->fog < bottom->fog); /* (further: more fog, a smaller F) */
    /* where each point is on the rectangle, by rows from the top left */
    CHECK(g[0].across == 0.0f && g[0].down == 0.0f && g[8].across == 1.0f && g[8].down == 1.0f);
    CHECK(g[5].across == 1.0f && g[5].down == 0.5f);

    /* further away: smaller and fogged more (clamped at 0) */
    {
        const float far_centre[3] = {0, 0, 9000.0f};
        BillboardPoint f[BILLBOARD_POINTS];

        CHECK(billboard_grid(ws, vs, far_centre, 100.0f, 200.0f, fog, f));
        CHECK(f[5].x - f[3].x < right->x - left->x);
        CHECK(f[4].fog == 0);
    }

    /* not drawn: behind the eye, or a point past the GS's range (a picture too near and big) */
    {
        const float behind[3] = {0, 0, -1500.0f};
        const float near_centre[3] = {0, 0, -900.0f};

        CHECK(!billboard_grid(ws, vs, behind, 100.0f, 200.0f, fog, g));
        CHECK(!billboard_grid(ws, vs, near_centre, 1000.0f, 1000.0f, fog, g));
    }
}

/* The native draw's form: the place turned to the camera, level, and the mesh block as program 0x000's data */
static void check_native(void) {
    /* a camera turned a quarter about y: its right is the world's -z (world_view's first row) */
    float wv[16] = {0};
    float place[16];
    const float centre[3] = {10.0f, -20.0f, 30.0f};
    uint32_t block[BILLBOARD_BLOCK_QWORDS * 4];
    const BillboardTexels texels = {0.25f, 0.0f, 0.75f, 1.0f};
    uint32_t words[4];
    uint64_t tag;

    wv[0] = 0.0f, wv[4] = 0.0f, wv[8] = -1.0f; /* row 0: right = (0, 0, -1) */
    wv[1] = 0.0f, wv[5] = 1.0f, wv[9] = 0.0f;
    wv[2] = 1.0f, wv[6] = 0.0f, wv[10] = 0.0f; /* row 2: forward = (1, 0, 0) */
    wv[15] = 1.0f;
    billboard_place(wv, centre, place);
    CHECK(place[0] == 0.0f && place[1] == 0.0f && place[2] == -1.0f); /* x: the camera's right */
    CHECK(place[4] == 0.0f && place[5] == 1.0f && place[6] == 0.0f);  /* y: down */
    CHECK(place[8] == 1.0f && place[9] == 0.0f && place[10] == 0.0f); /* z: away from the camera */
    CHECK(place[12] == 10.0f && place[13] == -20.0f && place[14] == 30.0f && place[15] == 1.0f);

    billboard_block(block, 70.0f, 90.0f, &texels, 0x1234567890ull, 0x40);
    CHECK(block[0] == 0x01000101u);               /* STCYCL 1, 1 */
    CHECK(block[1] == (0x6C000000u | 1u << 16 | 0x8000u)); /* UNPACK V4-32 of the tag to TOP+0 */
    memcpy(&tag, &block[2], 8);
    CHECK((tag & 0x7FFF) == 4 && ((tag >> 46) & 1) && ((tag >> 47) & 7) == 4 && (tag >> 60) == 3);
    CHECK(block[4] == 0x412u && block[5] == 0); /* ST, RGBAQ, XYZF2; the tag's w 0 */
    CHECK(block[6] == (0x6C000000u | 16u << 16 | 0x8000u | 1u)); /* the four corners to TOP+1 */
    memcpy(words, &block[7], 16); /* the top left's position */
    CHECK((int32_t)words[0] == -70 && (int32_t)words[1] == -90 && words[2] == 0 && words[3] == 1);
    memcpy(words, &block[7 + 4], 16); /* its normal, towards the camera, no ADC */
    CHECK(words[0] == 0 && words[1] == 0 && (int32_t)words[2] == -4096 && words[3] == 0);
    memcpy(words, &block[7 + 8], 16); /* its ST: the box's top left, z 1 */
    CHECK(words[0] == 1024 && words[1] == 0 && words[2] == 4096);
    memcpy(words, &block[7 + 12], 16); /* its colour */
    CHECK(words[0] == 0x80 && words[3] == 0x40);
    memcpy(words, &block[7 + 3 * 16], 16); /* the bottom right's position */
    CHECK((int32_t)words[0] == 70 && (int32_t)words[1] == 90);
    CHECK(block[71] == (0x6C000000u | 2u << 16 | 0x8000u | 0xA0u)); /* the A+D packet to TOP+0xA0 */
    CHECK(block[74] == 0xEu && block[76] == 0x34567890u && block[77] == 0x12u && block[78] == 6u);
    CHECK(block[80] == 0x14000000u); /* MSCAL 0x000 */
    CHECK(block[81] == 0 && block[83] == 0);
    CHECK(((tag >> 47) & 0x40) != 0); /* fading: blended */
    billboard_block(block, 70.0f, 90.0f, &texels, 0x1234567890ull, 0x80);
    memcpy(&tag, &block[2], 8);
    CHECK(((tag >> 47) & 0x7FF) == (4 | 0x08 | 0x10 | 0x20)); /* whole: strip, Gouraud, textured, fogged, no blend */
}

int main(void) {
    check_picture();
    check_grid();
    check_native();
    if (failures != 0) {
        fprintf(stderr, "arachnophobia_picture: %d failed\n", failures);
        return 1;
    }
    printf("arachnophobia_picture: ok\n");
    return 0;
}
