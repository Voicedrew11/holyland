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
    PORT_SCREEN_COUNT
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
