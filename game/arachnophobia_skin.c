/* arachnophobia_skin.c: PC-only. The white copy of a spider's texture table, with a smiling face
   (game/arachnophobia_skin.h). */
#include "arachnophobia_skin.h"

#include <string.h>

#define QWORD 16u
#define TABLE_HEADER 16u
#define TABLE_ENTRY 16u
#define GIF_PACKED 0u
#define GIF_IMAGE 2u
#define GIF_AD 0xEu
#define REG_BITBLTBUF 0x50u
#define REG_TRXREG 0x52u
#define VIF_DIRECT 0x50u
#define VIF_DIRECTHL 0x51u
#define PSMCT32 0x00u
#define PSMT8 0x13u
#define PSMT4 0x14u
#define INK 1u /* the colour index of the face's black; every other texel is index 0 */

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

size_t skin_table_size(const uint8_t *table, size_t size) {
    if (size < TABLE_HEADER) {
        return 0;
    }
    return read32(table);
}

/* ---- The pictures ---------------------------------------------------------------------------------------------------- */

typedef struct {
    uint32_t psm;   /* BITBLTBUF's DPSM */
    uint32_t width; /* TRXREG's */
    uint32_t height;
} Transfer;

/* an indexed picture of `bits` a texel at index 0, the face's texels at INK when it is the face's picture (runs off the
   picture cut at its edge) */
static void whiten_picture(uint8_t *texels, const Transfer *t, int bits, const SkinFace *face, int is_face) {
    size_t r;

    memset(texels, 0, (size_t)t->width * t->height * (size_t)bits / 8u);
    if (!is_face) {
        return;
    }
    for (r = 0; r < face->run_count; r++) {
        const SkinRun *run = &face->runs[r];
        uint32_t x;

        if (run->row >= t->height) {
            continue;
        }
        for (x = run->column; x < (uint32_t)run->column + run->length && x < t->width; x++) {
            size_t texel = (size_t)run->row * t->width + x;

            if (bits == 8) {
                texels[texel] = (uint8_t)INK;
            } else {
                texels[texel / 2] |= (uint8_t)(INK << ((texel & 1) * 4)); /* (PSMT4: the low nibble first) */
            }
        }
    }
}

/* a colour table: every entry white, INK's black (entry 1 is where it is stored, the GS's swap of entries 8-15 and
   16-23 leaving it) */
static void whiten_colours(uint8_t *colours, uint32_t count) {
    uint32_t i;

    for (i = 0; i < count; i++) {
        uint8_t *c = colours + i * 4u;
        uint8_t level = i == INK ? SKIN_BLACK : SKIN_WHITE;

        c[0] = c[1] = c[2] = level;
        c[3] = SKIN_ALPHA;
    }
}

/* ---- The table ----------------------------------------------------------------------------------------------------- */

typedef struct {
    const SkinFace *face;
    int pictures; /* the indexed pictures seen so far */
    int face_done;
} Walk;

/* An IMAGE packet's `bytes` texels of transfer t, whitened; 0 if it is not a transfer the skin knows */
static int whiten_image(uint8_t *data, size_t bytes, const Transfer *t, Walk *walk) {
    size_t texels = (size_t)t->width * t->height;
    int is_face;

    switch (t->psm) {
    case PSMT8:
    case PSMT4: {
        int bits = t->psm == PSMT8 ? 8 : 4;

        if (texels == 0 || texels * (size_t)bits / 8u > bytes) {
            return 0;
        }
        is_face = walk->pictures == walk->face->picture;
        whiten_picture(data, t, bits, walk->face, is_face);
        walk->face_done |= is_face;
        walk->pictures++;
        return 1;
    }
    case PSMCT32:
        if (texels == 0 || texels > 256 || texels * 4u > bytes) {
            return 0;
        }
        whiten_colours(data, (uint32_t)texels);
        return 1;
    default:
        return 0;
    }
}

/* One chunk's GIF data (`qwords` of them at data), whitened; 0 if it holds something the skin does not know */
static int whiten_gif(uint8_t *data, size_t qwords, Walk *walk) {
    Transfer t = {0, 0, 0};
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
                    t.psm = (uint32_t)(value >> 56) & 0x3Fu;
                    have_transfer |= 1;
                } else if (reg == REG_TRXREG) {
                    t.width = (uint32_t)value & 0xFFFu;
                    t.height = (uint32_t)(value >> 32) & 0xFFFu;
                    have_transfer |= 2;
                }
            }
        } else if (flag == GIF_IMAGE) {
            if (have_transfer != 3 || loops > qwords - q || !whiten_image(data + q * QWORD, loops * QWORD, &t, walk)) {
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

/* The chunk at `offset` of the copy (`size` bytes), whitened; 0 if it is not one the skin knows */
static int whiten_chunk(uint8_t *table, size_t size, uint32_t offset, Walk *walk) {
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
    return whiten_gif(data + QWORD, gif_qwords, walk);
}

size_t skin_build(const uint8_t *table, size_t size, const SkinFace *face, uint8_t *out, size_t room) {
    size_t table_size = skin_table_size(table, size);
    uint32_t count;
    uint32_t i;
    Walk walk = {face, 0, 0};

    if (table_size < TABLE_HEADER || table_size > size || table_size > room || face->runs == NULL) {
        return 0;
    }
    count = read32(table + 4);
    if (count == 0 || count > (table_size - TABLE_HEADER) / TABLE_ENTRY) {
        return 0;
    }
    memcpy(out, table, table_size);
    for (i = 0; i < count; i++) {
        if (!whiten_chunk(out, table_size, read32(out + TABLE_HEADER + i * TABLE_ENTRY), &walk)) {
            return 0;
        }
    }
    return walk.face_done ? table_size : 0;
}
