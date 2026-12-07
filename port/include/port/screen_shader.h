/* The screen shaders: the picture drawn into the window like a CRT shows it (the Vulkan presenter's,
   port/platform/present_vk_screen.hpp; the shaders in port/platform/shaders/, ported from Verdite1). A shader is one
   entry here (by number and by name: settings.json's display "screen_shader", --screen-shader, the player menu) and
   one in present_vk_screen.cpp's table of SPIR-V. */
#ifndef PORT_SCREEN_SHADER_H
#define PORT_SCREEN_SHADER_H

#include <stddef.h>
#include "port/own_text.h" /* OWN_WORD */
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PORT_SCREEN_OFF,         /* the picture scaled as the Scaling Filter says */
    PORT_SCREEN_SCANLINES,   /* dark gaps between the lines, the picture otherwise as drawn */
    PORT_SCREEN_CRT,         /* Timothy Lottes' CRT (public domain): a flat tube, an aperture grille */
    PORT_SCREEN_CRT_CURVED,  /* the same on a curved tube, a shadow mask */
    PORT_SCREEN_CRT_HYLLIAN, /* Hyllian's CRT (MIT): beams that widen with brightness, a phosphor mask (PORT_CRT_MASK_) */
    PORT_SCREEN_RETRO,       /* the retro look, every part its own setting: pixels, colour depth, dithering, tint,
                                scanlines, curvature, vignette (port/settings.h's retro_*) */
    PORT_SCREEN_COUNT
};

/* The retro shader's dithering patterns: how a value between two of the colour depth's levels is split between them,
   a cell of the pattern to a block of the picture (port/include/port/settings.h's retro_dither) */
enum {
    PORT_RETRO_DITHER_NONE,  /* no pattern: each colour rounded to the nearest level */
    PORT_RETRO_DITHER_BAYER2, /* a 2 x 2 ordered pattern */
    PORT_RETRO_DITHER_BAYER4, /* a 4 x 4 ordered pattern (the usual one) */
    PORT_RETRO_DITHER_BAYER8, /* an 8 x 8 ordered pattern: finer, for smooth skies */
    PORT_RETRO_DITHER_NOISE, /* a hash, not a pattern: no grid, a grain instead */
    PORT_RETRO_DITHER_COUNT
};

/* The retro shader's tints, laid over the (usually grey) picture (port/include/port/settings.h's retro_tint) */
enum {
    PORT_RETRO_TINT_NONE,
    PORT_RETRO_TINT_SEPIA,
    PORT_RETRO_TINT_GREEN, /* a green phosphor screen (the Game Boy's) */
    PORT_RETRO_TINT_AMBER, /* an amber monochrome monitor's */
    PORT_RETRO_TINT_COLD,  /* a little blue, for a night scene */
    PORT_RETRO_TINT_PURPLE,
    PORT_RETRO_TINT_BLUE,
    PORT_RETRO_TINT_RED,
    PORT_RETRO_TINT_PINK,
    PORT_RETRO_TINT_COUNT
};

/* Hyllian's phosphors, in window pixels: the plain ones suit a 1080p screen, the 4K ones are drawn larger so they still
   show at 2160p */
enum {
    PORT_CRT_MASK_NONE,
    PORT_CRT_MASK_APERTURE,    /* vertical stripes (Trinitron) */
    PORT_CRT_MASK_APERTURE_4K,
    PORT_CRT_MASK_SLOT,        /* stripes in staggered slots */
    PORT_CRT_MASK_SLOT_4K,
    PORT_CRT_MASK_DOT,         /* a delta of dots */
    PORT_CRT_MASK_DOT_4K,
    PORT_CRT_MASK_TV,          /* a television's shadow mask, compressed */
    PORT_CRT_MASK_COUNT
};

typedef struct {
    const char *name;  /* settings.json's and the command line's */
    const char *label; /* the player menu's */
} PortScreenShader;

static inline const PortScreenShader *port_screen_shader(int shader) {
    static const PortScreenShader shaders[PORT_SCREEN_COUNT] = {
        {"off", OWN_WORD("Off")},                 /* PORT_SCREEN_OFF (in the enum's order) */
        {"scanlines", OWN_WORD("Scanlines")},     /* PORT_SCREEN_SCANLINES */
        {"crt", OWN_WORD("CRT")},                 /* PORT_SCREEN_CRT */
        {"crt_curved", OWN_WORD("Curved CRT")},   /* PORT_SCREEN_CRT_CURVED */
        {"crt_hyllian", OWN_WORD("Hyllian CRT")}, /* PORT_SCREEN_CRT_HYLLIAN */
        {"retro", OWN_WORD("Retro")},             /* PORT_SCREEN_RETRO */
    };
    return shader >= 0 && shader < PORT_SCREEN_COUNT ? &shaders[shader] : NULL;
}

/* The shader named name, or -1 for none */
static inline int port_screen_shader_from_name(const char *name) {
    for (int s = 0; name != NULL && s < PORT_SCREEN_COUNT; s++) {
        if (strcmp(port_screen_shader(s)->name, name) == 0) {
            return s;
        }
    }
    return -1;
}

/* The retro shader's (PORT_SCREEN_RETRO) parts, as the shader takes them (port/include/port/settings.h's retro_*):
   what the player menu sets, in the units the fragment shader works in */
typedef struct {
    float pixels;        /* game pixels a block is wide and tall (1 to 8) */
    float bits;          /* bits a colour channel, 1 to 8 */
    float dither;        /* PORT_RETRO_DITHER_ */
    float dither_amount; /* how much of the pattern, 0 to 1 */
    float gray;          /* 0 or 1: black and white */
    float tint;          /* PORT_RETRO_TINT_ */
    float gamma;         /* 0.5 to 2 (1: the picture's) */
    float contrast;      /* 0.5 to 2 (1: the picture's) */
    float saturation;    /* 0 to 2 (1: the picture's) */
    float scanlines;     /* 0 to 1 */
    float curvature;     /* 0 or 1 */
    float vignette;      /* 0 to 1 */
    float brightness;    /* 1 to 2 */
    /* The tape's faults: Retro Look Pro's VHS_RetroLook, as Lunacid uses it */
    float vhs_chroma;    /* game pixels the colour comes apart at the edges (0 to 8) */
    float vhs_wobble;    /* the sideways wave, 0 to 1 (3 game pixels at 1) */
    float vhs_noise;     /* the tape's bright dashes, 0 to 1 */
    float vhs_cut;       /* a dash must be brighter than this to show, 0 to 1 */
    float vhs_slip;      /* the picture's jump, 0 to 1 (a tenth of its height at 1) */
    float vhs_bars;      /* black bars at the top and bottom, 0 to 1 */
    float time;          /* the clock, in seconds: the dashes, wave and slip move with it */
} PortRetroLook;

/* The grid the shaders draw on: the game's columns, and its lines as beams. Every game line is a beam where the
   picture on screen has 3 window pixels a line or more; below that (448 lines under 1344 pixels high) a beam is two
   game lines, averaged, so the gaps between beams still show. */
typedef struct {
    float columns;       /* the game's pixels across */
    float lines;         /* beams down */
    float rows_per_beam; /* the game's lines in a beam: 1 or 2 */
} PortScreenGrid;

/* picture_w x picture_h drawn at scale_x x scale_y (port_gs_native_scale_x, port_gs_native_scale), shown letterbox_h
   window pixels high. Scales under 1 are taken as 1. */
PortScreenGrid port_screen_grid(int picture_w, int picture_h, int scale_x, int scale_y, int letterbox_h);

#ifdef __cplusplus
}
#endif

#endif
