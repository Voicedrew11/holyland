/* arachnophobia_picture.h: PC-only. The picture Arachnophobia draws in a spider's place (game/arachnophobia.h), put
   into a copy of the spider's own texture table, so that the game sends it to GS memory where the spider's textures
   go, as it sends theirs, and nothing else there is overwritten.

   The table is the one a model's texture_data points at (gfx/texture.h, TextureTableHeader: a header, entries,
   chunks). Each chunk is a DMA packet as TextureTable_QueueEnabled sends it: a size quadword, a VIF DIRECT, then GIF
   data: for each picture an A+D packet of the four transfer registers (BITBLTBUF, TRXPOS, TRXREG, TRXDIR) and an
   IMAGE packet of its texels. A spider's pictures are indexed (PSMT8 or PSMT4), each followed by its colour table
   (PSMCT32). In the copy the first PSMT8 picture holds the new picture (scaled to its size, nearest texel) and the
   colour table after it the new colours; everything else is as it was. Offsets in a table are from its start, so the
   copy works wherever it is put.

   Plain bytes in and out, nothing of the game's: tested by tests/arachnophobia_picture_test.c. */
#ifndef GAME_ARACHNOPHOBIA_PICTURE_H
#define GAME_ARACHNOPHOBIA_PICTURE_H

#include <stddef.h>
#include <stdint.h>

/* A square picture of colour indices and its 256 colours (R, G, B, the GS's alpha: 0x80 opaque), in index order */
typedef struct {
    uint32_t side;
    const uint8_t *texels; /* side x side, by rows */
    const uint8_t *colours;
} IndexedPicture;

/* Where the copy's picture goes in GS memory, for the TEX0 that draws it */
typedef struct {
    uint32_t tbp;         /* BITBLTBUF's DBP of the picture */
    uint32_t tbw;         /* its DBW */
    uint32_t width, height;
    uint32_t cbp;         /* the colour table's DBP */
} PicturePlace;

/* A table's size in bytes as its header gives it (TextureTableHeader.packet_size), or 0 if `size` bytes are too few
   to hold a header */
size_t picture_table_size(const uint8_t *table, size_t size);

/* Writes the copy of `table` (its `size` bytes) holding `picture` into out, which has room for `room` bytes, and where
   it goes into place. Returns the copy's size, or 0 if the table is not one it knows (a chunk outside the table, a
   transfer it cannot read or that is not at the top left of its picture, no PSMT8 picture, or none with a 256-colour
   table after it): then out and place hold nothing to use. */
size_t picture_build(const uint8_t *table, size_t size, const IndexedPicture *picture, uint8_t *out, size_t room,
                     PicturePlace *place);

/* The GS's TEX0 that draws the picture at place: modulated by the vertex colour, its alpha the colours', the colour
   table loaded with it */
uint64_t picture_tex0(const PicturePlace *place);

#endif
