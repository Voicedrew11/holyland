/* arachnophobia_skin.h: PC-only. The skin Arachnophobia gives a spider (game/arachnophobia.h): a copy of its model's
   texture table, every colour plain white, with a smiling face drawn in black on one of its pictures.

   The table is the one a model's texture_data points at (gfx/texture.h, TextureTableHeader: a header, entries,
   chunks). Each chunk is a DMA packet as TextureTable_QueueEnabled sends it: a size quadword, a VIF DIRECT, then GIF
   data: for each picture an A+D packet of the four transfer registers (BITBLTBUF, TRXPOS, TRXREG, TRXDIR) and an
   IMAGE packet of its texels. A spider's pictures are indexed (PSMT8 or PSMT4), each followed by its colour table
   (PSMCT32). The copy has every texel at index 0, every colour white, and the face's texels at index 1, black (runs of
   texels the face's table lists: which ones show a smiley depends on each head's texture coordinates).
   Offsets in a table are from its start, so the copy works wherever it is put.

   Plain bytes in and out, nothing of the game's: tested by tests/arachnophobia_skin_test.c. */
#ifndef GAME_ARACHNOPHOBIA_SKIN_H
#define GAME_ARACHNOPHOBIA_SKIN_H

#include <stddef.h>
#include <stdint.h>

/* A run of the face's texels along a row of its picture */
typedef struct {
    uint16_t row;
    uint16_t column; /* the first */
    uint16_t length;
} SkinRun;

/* The face: the texels of one picture of the table to paint black (game/arachnophobia_faces.inc, drawn on each spider's
   head by tools/arachnophobia_faces.py) */
typedef struct {
    int picture; /* the table's indexed pictures counted from 0, in the order they are sent */
    const SkinRun *runs;
    size_t run_count;
} SkinFace;

/* The white and the black, as a colour table entry's bytes R, G, B, A. White is the GS's 1.0 (0x80: the texture
   times the light, no brighter), so the skin shows lit as the model was, never glowing; alpha 0x80 is opaque. */
#define SKIN_WHITE 0x80
#define SKIN_BLACK 0x08
#define SKIN_ALPHA 0x80

/* A table's size in bytes as its header gives it (TextureTableHeader.packet_size), or 0 if `size` bytes are too few
   to hold a header */
size_t skin_table_size(const uint8_t *table, size_t size);

/* Writes the white copy of `table` (its `size` bytes, skin_table_size's) into out, which has room for `room` bytes.
   Returns the copy's size, or 0 if the table is not one it knows (a chunk outside the table, a transfer it cannot
   read, a picture that is not indexed, or the face's picture missing): then out holds nothing to use. */
size_t skin_build(const uint8_t *table, size_t size, const SkinFace *face, uint8_t *out, size_t room);

#endif
