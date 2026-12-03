/* arachnophobia_billboard.c: PC-only. The picture's grid on the screen (game/arachnophobia_billboard.h). */
#include "arachnophobia_billboard.h"

#include <math.h>
#include <string.h>

#define GS_CENTRE 2048.0f
#define GS_REACH 2047.0f   /* VU1's programs drop a vertex further than this from the centre */
#define NEAREST_W 1.0f     /* c.w below this: at or behind the eye */
#define Z_MOST 16777215.0f /* XYZF2's 24 bits */

/* m * v for a point v (w 1), as sceVu0's matrices multiply: column c is m[4c] to m[4c + 3] */
static void transform(const float m[16], const float v[3], float out[4]) {
    int row;

    for (row = 0; row < 4; row++) {
        out[row] = m[row] * v[0] + m[4 + row] * v[1] + m[8 + row] * v[2] + m[12 + row];
    }
}

/* One point: the middle (clip space) moved by d in the camera's space; 0 if it is not to be drawn */
static int project(const float middle[4], const float view_screen[16], const float d[3], const float fog[4],
                   BillboardPoint *out) {
    float clip[4];
    float q;
    float sx;
    float sy;
    float z;
    float f;
    int row;

    for (row = 0; row < 4; row++) {
        clip[row] = middle[row] + view_screen[row] * d[0] + view_screen[4 + row] * d[1] + view_screen[8 + row] * d[2];
    }
    if (!(clip[3] >= NEAREST_W)) {
        return 0;
    }
    q = 1.0f / clip[3];
    sx = clip[0] * q;
    sy = clip[1] * q;
    z = clip[2] * q;
    if (!(sx >= GS_CENTRE - GS_REACH && sx <= GS_CENTRE + GS_REACH && sy >= GS_CENTRE - GS_REACH &&
          sy <= GS_CENTRE + GS_REACH && z >= 0.0f)) {
        return 0;
    }
    f = fog[2] + fog[3] * q;
    out->x = (int32_t)(sx * 16.0f);
    out->y = (int32_t)(sy * 16.0f);
    out->z = (uint32_t)(z < Z_MOST ? z : Z_MOST);
    out->fog = (uint8_t)(f <= 0.0f ? 0 : f >= 255.0f ? 255 : (int)f);
    return 1;
}

int billboard_grid(const float world_screen[16], const float view_screen[16], const float centre[3], float half_width,
                   float half_height, const float fog[4], BillboardPoint out[BILLBOARD_POINTS]) {
    const float step = 2.0f / (float)(BILLBOARD_SIDE - 1);
    float middle[4];
    int i;
    int j;

    transform(world_screen, centre, middle);
    for (j = 0; j < BILLBOARD_SIDE; j++) {
        for (i = 0; i < BILLBOARD_SIDE; i++) {
            BillboardPoint *p = &out[j * BILLBOARD_SIDE + i];
            /* (the camera's y is down the screen: the top row is at -half_height, leaned away to +z) */
            float dy = (-1.0f + step * (float)j) * half_height;
            float d[3];

            d[0] = (-1.0f + step * (float)i) * half_width;
            d[1] = dy;
            d[2] = -dy * BILLBOARD_LEAN;
            if (!project(middle, view_screen, d, fog, p)) {
                return 0;
            }
            p->across = (float)i / (float)(BILLBOARD_SIDE - 1);
            p->down = (float)j / (float)(BILLBOARD_SIDE - 1);
        }
    }
    return 1;
}

/* ---- The native draw's form ---------------------------------------------------------------------------------------- */

void billboard_place(const float world_view[16], const float centre[3], float place[16]) {
    /* (the camera's right in the world is world_view's first row; level, made whole) */
    float rx = world_view[0];
    float rz = world_view[8];
    float length = sqrtf(rx * rx + rz * rz);

    if (!(length > 1e-6f)) {
        rx = 1.0f;
        rz = 0.0f;
        length = 1.0f;
    }
    rx /= length;
    rz /= length;
    memset(place, 0, 16 * sizeof(float));
    place[0] = rx; /* x: right */
    place[2] = rz;
    place[5] = 1.0f; /* y: down */
    place[8] = -rz; /* z: away from the camera, level (x cross y) */
    place[10] = rx;
    place[12] = centre[0];
    place[13] = centre[1];
    place[14] = centre[2];
    place[15] = 1.0f;
}

#define VIF_STCYCL_1_1 0x01000101u
#define VIF_MSCAL_000 0x14000000u
#define GIF_PRE ((uint64_t)1 << 46)
#define GIF_EOP ((uint64_t)1 << 15)
#define GIF_STRIP_PRIM (4u | 0x08u /* IIP */ | 0x10u /* TME */ | 0x20u /* FGE */)
#define GIF_PRIM_ABE 0x40u
#define GS_TEX0_1 0x06u
#define CORNERS 4

/* an UNPACK V4-32 of `qwords` to VU1 at TOPS + address; returns where its data go */
static uint32_t *unpack(uint32_t *at, uint32_t qwords, uint32_t address) {
    *at++ = 0x6C000000u | qwords << 16 | 0x8000u | address;
    return at;
}

static uint32_t *put_words(uint32_t *at, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    at[0] = a;
    at[1] = b;
    at[2] = c;
    at[3] = d;
    return at + 4;
}

static uint32_t fixed12(float v) {
    return (uint32_t)(int32_t)lrintf(v * 4096.0f);
}

void billboard_block(uint32_t block[BILLBOARD_BLOCK_QWORDS * 4], float half_width, float half_height,
                     const BillboardTexels *texels, uint64_t tex0, uint8_t alpha) {
    /* the strip: top left, bottom left, top right, bottom right (the world's y is down) */
    const int across[CORNERS] = {0, 0, 1, 1};
    const int down[CORNERS] = {0, 1, 0, 1};
    /* (blended only while it fades: whole, the alpha test alone leaves out the picture's clear texels, as the spider's
       own parts are drawn; a blend there would make it a decal to the scene renderer, its clear texels' Z written) */
    uint32_t prim = GIF_STRIP_PRIM | (alpha < 0x80u ? GIF_PRIM_ABE : 0u);
    uint64_t tag = (uint64_t)CORNERS | GIF_EOP | GIF_PRE | (uint64_t)prim << 47 | (uint64_t)3 << 60;
    uint64_t ad_tag = 1u | GIF_EOP | (uint64_t)1 << 60;
    uint32_t *at = block;
    int k;

    memset(block, 0, BILLBOARD_BLOCK_QWORDS * 16);
    *at++ = VIF_STCYCL_1_1;
    /* TOP+0: the strip's GIF tag (ST, RGBAQ, XYZF2) */
    at = unpack(at, 1, 0);
    at = put_words(at, (uint32_t)tag, (uint32_t)(tag >> 32), 0x412u, 0);
    /* TOP+1+4k: position (ITOF0, w 1), normal (ITOF12: towards the camera, no ADC), ST (ITOF12, z 1), colour */
    at = unpack(at, CORNERS * 4, 1);
    for (k = 0; k < CORNERS; k++) {
        float x = across[k] ? half_width : -half_width;
        float y = down[k] ? half_height : -half_height;
        float s = across[k] ? texels->s1 : texels->s0;
        float t = down[k] ? texels->t1 : texels->t0;

        at = put_words(at, (uint32_t)(int32_t)lrintf(x), (uint32_t)(int32_t)lrintf(y), 0, 1);
        at = put_words(at, 0, 0, fixed12(-1.0f), 0);
        at = put_words(at, fixed12(s), fixed12(t), fixed12(1.0f), 0);
        at = put_words(at, 0x80, 0x80, 0x80, alpha);
    }
    /* TOP+0xA0: the A+D packet kicked before the strip: the texture */
    at = unpack(at, 2, 0xA0);
    at = put_words(at, (uint32_t)ad_tag, (uint32_t)(ad_tag >> 32), 0xEu, 0);
    at = put_words(at, (uint32_t)tex0, (uint32_t)(tex0 >> 32), GS_TEX0_1, 0);
    *at = VIF_MSCAL_000;
}
