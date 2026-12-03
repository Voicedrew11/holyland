/* arachnophobia_billboard.h: PC-only. The rectangle Arachnophobia draws its picture on in a spider's place
   (game/arachnophobia.h), standing at the spider and turned to the camera, in two forms.

   As a part of the spider's model (the native draw's): a mesh of program 0x000's, one strip of four corners
   (billboard_block), at a place turned to face the camera about the world's upright (billboard_place). The pictures
   between game frames move it as they move the model's own parts: with the spider and with the camera.

   Without the native draw (--renderer gs), as GIF triangles: projected as VU1's programs project the world's vertices (c = M * v; x, y, z = c / c.w; the fog fog.z + fog.w / c.w), so that it is
   Z tested and fogged as the spider would have been.

   It is a grid of BILLBOARD_SIDE x BILLBOARD_SIDE points, its top leaned a little away from the camera
   (BILLBOARD_LEAN), drawn as triangles: so that the pictures between game frames move it with the camera, as the
   world is moved, and not as a flat 2D item (port/platform/frame_interp.c's item_mesh: triangles whose Z varies,
   their texture coordinates a function of the screen fitted from at least 8 vertices).

   Its centre goes through world_screen_matrix, which holds the mirror image's reflection in the mirror passes
   (camera mode 1), and its size is in the camera's units (view_screen_matrix): so in a reflection it stands where the
   spider's reflection would.

   Matrices are the game's (sceVu0's): 16 floats, four columns, the translation in 12 to 14. Plain numbers in and out,
   nothing of the game's: tested by tests/arachnophobia_picture_test.c. */
#ifndef GAME_ARACHNOPHOBIA_BILLBOARD_H
#define GAME_ARACHNOPHOBIA_BILLBOARD_H

#include <stdint.h>

#define BILLBOARD_SIDE 3
#define BILLBOARD_POINTS (BILLBOARD_SIDE * BILLBOARD_SIDE)
#define BILLBOARD_LEAN 0.25f /* the top's depth behind the middle, for each unit it is above it */

/* A point of the grid as the GS's XYZF2 takes it, and where it is on the rectangle */
typedef struct {
    int32_t x, y; /* 12.4 fixed point, in the GS's 4096 x 4096 */
    uint32_t z;
    uint8_t fog; /* 255: none; 0: the fog's colour */
    float across, down; /* 0 to 1: left to right, top to bottom of the rectangle */
} BillboardPoint;

/* The grid of the rectangle half_width across and half_height up and down from `centre` (world units), seen through
   world_screen (the world to the GS's screen) and view_screen (the camera to the screen), fogged by fog (the model's fog
   block's first four floats), by rows from the top left. Returns 0 if it is not to be drawn: a point behind the near
   plane, or outside the GS's drawing range (where VU1's programs drop a triangle). */
int billboard_grid(const float world_screen[16], const float view_screen[16], const float centre[3], float half_width,
                   float half_height, const float fog[4], BillboardPoint out[BILLBOARD_POINTS]);

/* ---- The native draw's form ---------------------------------------------------------------------------------------- */

/* The part's place (the part to the world, sceVu0's layout): at `centre`, its x the camera's right made level, its y
   the world's down, its z away from the camera (level); no scale. world_view is the world to the camera. */
void billboard_place(const float world_view[16], const float centre[3], float place[16]);

/* The picture's texture coordinates: its box in the texture, 0 to 1 (left, top, right, bottom) */
typedef struct {
    float s0, t0, s1, t1;
} BillboardTexels;

#define BILLBOARD_BLOCK_QWORDS 21

/* Writes the mesh into block (BILLBOARD_BLOCK_QWORDS quadwords): VIF codes that UNPACK a strip of four corners (half_width
   and half_height from the place's middle, in world units; the normal towards the camera; colour 0x80, alpha `alpha`) and
   an A+D packet of tex0 into VU1 as a model part's data block does, then MSCAL 0x000. */
void billboard_block(uint32_t block[BILLBOARD_BLOCK_QWORDS * 4], float half_width, float half_height,
                     const BillboardTexels *texels, uint64_t tex0, uint8_t alpha);

#endif
