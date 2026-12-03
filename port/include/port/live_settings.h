/* The settings that change while the game runs (port/overlay/live_settings.c): what the overlay's switches set, and
   the test changes of KF4_SET_AT. A change sets port_options (this run) and port_settings (settings.json, written a
   second later) and passes it on to what applies it, the same way from either. The game's thread. */
#ifndef PORT_LIVE_SETTINGS_H
#define PORT_LIVE_SETTINGS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PORT_LIVE_WIDESCREEN,        /* PORT_SHAPE_ (port/include/port/widescreen.h): 0 off, 1 16:9, ... */
    PORT_LIVE_NATIVE_WIDESCREEN, /* 0 or 1: with widescreen, the renderer's picture drawn with more pixels across */
    PORT_LIVE_NATIVE_SCALE,      /* 0 (auto) or 1 to 4: the renderer's resolution, times the PS2's */
    PORT_LIVE_FRAME_RATE,        /* pictures a second: 30 to 240, PORT_FRAME_RATE_MONITOR or _UNLOCKED */
    PORT_LIVE_DRAW_DISTANCE,     /* PORT_DRAW_DISTANCE_ */
    PORT_LIVE_NATIVE_DRAW,       /* PORT_ND_* kinds; those the renderer does not draw are left out */
    PORT_LIVE_SKY,               /* PORT_SKY_: how the sky is drawn natively */
    PORT_LIVE_ANTIALIAS,         /* PORT_AA_*: the picture's anti-aliasing (port/antialias.h) */
    PORT_LIVE_NATIVE_2D,         /* 0 ps2 or 1 smooth: the 2D at a larger scale */
    PORT_LIVE_FONT,              /* 0 ps2 or 1 sharp: the game's font (GSN_FONT_*) */
    PORT_LIVE_GLYPHS,            /* GSN_GLYPHS_*: the controller's buttons the menus show */
    PORT_LIVE_GAME_SPEED,        /* the whole game's clock, 1x to 2x in quarters (1.25: a quarter faster) */
    PORT_LIVE_ARACHNOPHOBIA,     /* 0 or 1: the spiders drawn without legs, white, smiling and silent */
    PORT_LIVE_COUNT
} PortLiveSetting;

/* The setting changed to value (whole for the settings that take whole numbers, a fraction for the game
   speed's quarters), from the next vblank. Returns the value that took effect, after the setter's own
   clamp, so a caller can say when a request was not taken as asked. */
double port_live_set(PortLiveSetting setting, double value);

/* KF4_SET_AT=VBLANK:NAME=VALUE,... (each vblank) the test changes due by now, as the overlay makes them: NAME is the
   setting's in lower case without PORT_LIVE_ (native_widescreen, native_scale, ...), VALUE a number, whole
   or fractional (1.25, 0x... too) */
void port_live_vblank(void);

#ifdef __cplusplus
}
#endif

#endif
