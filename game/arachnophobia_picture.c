/* arachnophobia_picture.c: PC-only. A spider's texture table holding the picture drawn in its place
   (game/arachnophobia_picture.h). */
#include "arachnophobia_picture.h"

#include <string.h>

#define QWORD 16u
#define TABLE_HEADER 16u
#define TABLE_ENTRY 16u
#define GIF_PACKED 0u
#define GIF_IMAGE 2u
#define GIF_AD 0xEu
#define REG_BITBLTBUF 0x50u
#define REG_TRXPOS 0x51u
#define REG_TRXREG 0x52u
#define VIF_DIRECT 0x50u
#define VIF_DIRECTHL 0x51u
#define PSMCT32 0x00u
#define PSMT8 0x13u
#define PSMT4 0x14u
#define COLOURS 256u

static uint32_t read32(const uint8_t *p) {
    uint32_t v;

    memcpy(&v, p, sizeof(v));
    return v;
}

static uint64_t read64(const uint8_t *p) {
    uint64_t v;

    memcpy(&v, p, sizeof(v));
    return v;
}

size_t picture_table_size(const uint8_t *table, size_t size) {
    if (size < TABLE_HEADER) {
        return 0;
    }
    return read32(table);
}

static uint32_t log2_up(uint32_t n) {
    uint32_t bits = 0;

    while ((1u << bits) < n && bits < 10) {
        bits++;
    }
    return bits;
}

uint64_t picture_tex0(const PicturePlace *place) {
    return (uint64_t)place->tbp | (uint64_t)place->tbw << 14 | (uint64_t)PSMT8 << 20 |
           (uint64_t)log2_up(place->width) << 26 | (uint64_t)log2_up(place->height) << 30 |
           (uint64_t)1 << 34 /* TCC: the colours' alpha */ | (uint64_t)0 << 35 /* TFX: modulate */ |
           (uint64_t)place->cbp << 37 | (uint64_t)PSMCT32 << 51 | (uint64_t)1 << 61 /* CLD: load the colours */;
}

/* ---- The pictures ---------------------------------------------------------------------------------------------------- */

typedef struct {
    uint32_t psm;   /* BITBLTBUF's DPSM */
    uint32_t dbp, dbw;
    uint32_t width; /* TRXREG's */
    uint32_t height;
    uint32_t at_origin; /* TRXPOS's destination 0, 0 */
} Transfer;

typedef enum { LOOKING, PICTURE_DONE, ALL_DONE } Stage;

typedef struct {
    const IndexedPicture *picture;
    PicturePlace *place;
    Stage stage;
} Walk;

/* the picture scaled into a w x h PSMT8 transfer, nearest texel */
static void put_picture(uint8_t *texels, uint32_t w, uint32_t h, const IndexedPicture *p) {
    uint32_t x;
    uint32_t y;

    for (y = 0; y < h; y++) {
        const uint8_t *row = p->texels + (size_t)(y * p->side / h) * p->side;

        for (x = 0; x < w; x++) {
            texels[(size_t)y * w + x] = row[x * p->side / w];
        }
    }
}

/* the colours in the order the GS keeps a 256-entry table sent as 16 x 16 (CSM1: entries 8-15 and 16-23 of each 32
   swapped) */
static void put_colours(uint8_t *out, const uint8_t *colours) {
    uint32_t i;

    for (i = 0; i < COLOURS; i++) {
        uint32_t at = (i & ~0x18u) | ((i & 0x08u) << 1) | ((i & 0x10u) >> 1);

        memcpy(out + at * 4u, colours + i * 4u, 4);
    }
}

/* An IMAGE packet's `bytes` texels of transfer t, the picture put in where it goes; 0 if it is not a transfer this
   knows */
static int take_image(uint8_t *data, size_t bytes, const Transfer *t, Walk *walk) {
    size_t texels = (size_t)t->width * t->height;

    switch (t->psm) {
    case PSMT8:
    case PSMT4:
        if (texels == 0 || texels * (t->psm == PSMT8 ? 8u : 4u) / 8u > bytes) {
            return 0;
        }
        if (walk->stage == LOOKING && t->psm == PSMT8) {
            if (!t->at_origin) {
                return 0;
            }
            put_picture(data, t->width, t->height, walk->picture);
            walk->place->tbp = t->dbp;
            walk->place->tbw = t->dbw;
            walk->place->width = t->width;
            walk->place->height = t->height;
            walk->stage = PICTURE_DONE;
        }
        return 1;
    case PSMCT32:
        if (texels == 0 || texels > COLOURS || texels * 4u > bytes) {
            return 0;
        }
        if (walk->stage == PICTURE_DONE) {
            if (texels != COLOURS || t->width != 16 || !t->at_origin) {
                return 0;
            }
            put_colours(data, walk->picture->colours);
            walk->place->cbp = t->dbp;
            walk->stage = ALL_DONE;
        }
        return 1;
    default:
        return 0;
    }
}

/* One chunk's GIF data (`qwords` of them at data); 0 if it holds something this does not know */
static int take_gif(uint8_t *data, size_t qwords, Walk *walk) {
    Transfer t = {0, 0, 0, 0, 0, 0};
    int have_transfer = 0;
    size_t q = 0;

    while (q < qwords) {
        uint64_t tag = read64(data + q * QWORD);
        uint64_t regs = read64(data + q * QWORD + 8);
        size_t loops = (size_t)(tag & 0x7FFF);
        uint32_t flag = (uint32_t)(tag >> 58) & 3u;
        uint32_t nreg = (uint32_t)(tag >> 60) & 0xFu;
        size_t i;

        q++;
        if (flag == GIF_PACKED) {
            if (nreg != 1 || (regs & 0xF) != GIF_AD || loops > qwords - q) {
                return 0;
            }
            for (i = 0; i < loops; i++, q++) {
                uint64_t value = read64(data + q * QWORD);
                uint32_t reg = (uint32_t)read64(data + q * QWORD + 8) & 0xFFu;

                if (reg == REG_BITBLTBUF) {
                    t.dbp = (uint32_t)(value >> 32) & 0x3FFFu;
                    t.dbw = (uint32_t)(value >> 48) & 0x3Fu;
                    t.psm = (uint32_t)(value >> 56) & 0x3Fu;
                    have_transfer |= 1;
                } else if (reg == REG_TRXREG) {
                    t.width = (uint32_t)value & 0xFFFu;
                    t.height = (uint32_t)(value >> 32) & 0xFFFu;
                    have_transfer |= 2;
                } else if (reg == REG_TRXPOS) {
                    t.at_origin = (value >> 32 & 0x07FF07FFu) == 0;
                    have_transfer |= 4;
                }
            }
        } else if (flag == GIF_IMAGE) {
            if (have_transfer != 7 || loops > qwords - q || !take_image(data + q * QWORD, loops * QWORD, &t, walk)) {
                return 0;
            }
            q += loops;
            have_transfer = 0;
        } else {
            return 0;
        }
    }
    return 1;
}

/* The chunk at `offset` of the copy (`size` bytes); 0 if it is not one this knows */
static int take_chunk(uint8_t *table, size_t size, uint32_t offset, Walk *walk) {
    size_t qwords;
    uint32_t vif;
    uint8_t *data;
    size_t gif_qwords;

    if (offset % QWORD != 0 || (size_t)offset + 2u * QWORD > size) {
        return 0;
    }
    qwords = read32(table + offset) & 0xFFFFu; /* the chunk's quadwords after its first */
    if (qwords < 1 || qwords > (size - offset) / QWORD - 1) {
        return 0;
    }
    data = table + offset + QWORD;
    vif = read32(data + 12);
    if (read32(data) != 0 || read32(data + 4) != 0 || read32(data + 8) != 0 ||
        (((vif >> 24) & 0x7Fu) != VIF_DIRECT && ((vif >> 24) & 0x7Fu) != VIF_DIRECTHL)) {
        return 0;
    }
    gif_qwords = vif & 0xFFFFu;
    if (gif_qwords == 0 || gif_qwords > qwords - 1) {
        return 0;
    }
    return take_gif(data + QWORD, gif_qwords, walk);
}

size_t picture_build(const uint8_t *table, size_t size, const IndexedPicture *picture, uint8_t *out, size_t room,
                     PicturePlace *place) {
    size_t table_size = picture_table_size(table, size);
    uint32_t count;
    uint32_t i;
    Walk walk = {picture, place, LOOKING};

    memset(place, 0, sizeof(*place));
    if (table_size < TABLE_HEADER || table_size > size || table_size > room || picture->side == 0 ||
        picture->texels == NULL || picture->colours == NULL) {
        return 0;
    }
    count = read32(table + 4);
    if (count == 0 || count > (table_size - TABLE_HEADER) / TABLE_ENTRY) {
        return 0;
    }
    memcpy(out, table, table_size);
    for (i = 0; i < count; i++) {
        if (!take_chunk(out, table_size, read32(out + TABLE_HEADER + i * TABLE_ENTRY), &walk)) {
            memset(place, 0, sizeof(*place));
            return 0;
        }
    }
    if (walk.stage != ALL_DONE) {
        memset(place, 0, sizeof(*place));
        return 0;
    }
    return table_size;
}
