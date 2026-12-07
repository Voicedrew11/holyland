/* The player's settings (port/overlay/settings.c): what the player menu (F1) changes, kept in
   settings.json in the user's data folder. Options on the command line override them for that run.
   A run that is headless or plays a pad script (--input) reads no settings.json, so tests stay the
   same whatever the player has chosen. */
#ifndef PORT_SETTINGS_H
#define PORT_SETTINGS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ASPECT_4_3 0     /* the TV's 4:3, whatever the window's shape */
#define ASPECT_STRETCH 1 /* the whole window */

/* --game-speed, settings.json's mods.game_speed, the player menu's Game speed and KF4_SET_AT all take and
   clamp the game's whole clock to this range, in quarters (1: the PS2's rate, 2: twice as fast) */
#define PORT_GAME_SPEED_LOW  1.0
#define PORT_GAME_SPEED_HIGH 2.0

typedef struct {
    /* Display */
    int window_height;     /* the window's height in pixels; 896 by default */
    int window_width;      /* its width in pixels (a monitor's size: 2560 x 1600, 3440 x 1440...), or 0 to follow
                              the picture's shape (4:3, or 16:9 with widescreen); 0 by default */
    int fullscreen;        /* borderless, on the whole screen */
    int aspect;            /* ASPECT_ */
    int vsync;             /* wait for the screen's refresh to show each picture */
    int smooth;            /* scale the picture with bilinear filtering (else nearest) */
    int scaling;           /* PORT_SCALING_: sharp (nearest), smooth (bilinear) or best (port_video_scaling) */
    float sharpen;         /* the sharpening after the scaling, 0 (none) to 1 */
    int deinterlace;       /* the ways the PC picture differs from the GS's (port_options) */
    int progressive;
    int anti_blur;
    int adapt_width;
    int whole_frame;
    int seamless_scroll;   /* the scrolling textures without a seam (port_options.seamless_scroll; on) */
    int flicker_filter;    /* the game's flicker filter, as on the PS2 (port_options.flicker_filter; off) */
    int interlaced_menus;  /* the menus a field at a time, for a CRT (port_options.interlaced_menus; off) */
    int screen_shader;     /* the picture drawn like a CRT shows it: PORT_SCREEN_, port/screen_shader.h (off) */
    int crt_mask;          /* Hyllian's CRT's phosphors: PORT_CRT_MASK_ (aperture) */
    int crt_curvature;     /* Hyllian's CRT on a curved tube (off) */
    int crt_scanlines;     /* Hyllian's CRT's scanline strength, percent (72, Hyllian's) */
    int crt_brightness;    /* Hyllian's CRT's brightness boost, percent, 100 to 200 (100) */
    /* Retro (PORT_SCREEN_RETRO): the retro look's parts, each a setting of the player menu's */
    int retro_pixels;         /* game pixels a block is wide and tall, 1 to 8 (1) */
    int retro_bits;           /* bits a colour channel: 1 is two levels, 8 the picture's own (5) */
    int retro_dither;         /* PORT_RETRO_DITHER_ (bayer 4x4) */
    int retro_dither_amount;  /* how much of the dither pattern, percent, 0 to 100 (100) */
    int retro_gray;           /* black and white (off) */
    int retro_tint;           /* PORT_RETRO_TINT_ (none) */
    int retro_gamma;          /* gamma as a percent of the picture's, 50 to 200 (100) */
    int retro_contrast;       /* contrast, percent, 50 to 200 (100) */
    int retro_saturation;     /* colour, percent, 0 to 200 (100) */
    int retro_scanlines;      /* the dark gaps between the game's lines, percent (0) */
    int retro_curvature;      /* a rounded screen with dark corners (off) */
    int retro_vignette;       /* dark corners, percent (0) */
    int retro_brightness;     /* light added back for what the mask and scanlines take away, percent, 100 to 200 (100) */
    /* The tape's faults (a VHS cassette's), all off unless a preset turns them on */
    int retro_vhs_chroma;     /* game pixels the colour comes apart at the picture's edges (0, off) */
    int retro_vhs_wobble;     /* the slow wave that sways the picture sideways, percent (0) */
    int retro_vhs_noise;      /* the tape's bright dashes, percent (0) */
    int retro_vhs_cut;        /* how bright a dash must be to show: 0 all of them, 100 none (50) */
    int retro_vhs_slip;       /* how far the picture jumps now and then, percent of 10% of its height (0) */
    int retro_vhs_bars;       /* black bars at the top and bottom, percent (0) */
    int widescreen;        /* the opt-in wide picture: PORT_SHAPE_ (port_options.widescreen; "off", "16:9", ...) */
    int widescreen_hud;    /* with it, the HUD's area: PORT_HUD_ (port_options.widescreen_hud; "corner", "16:9", ...) */
    int fov;               /* the 3D view's horizontal field, degrees at 4:3 (port_options.fov; 64, the game's) */
    int frame_rate;        /* 30 (the PS2's), or the opt-in higher rates, interpolated: pictures a second, or
                              PORT_FRAME_RATE_MONITOR or _UNLOCKED (port_options.frame_rate) */
    int tearing;           /* unlocked's swapchain immediate, not mailbox (port_options.tearing; off) */
    int adaptive_sync;     /* for a VRR screen: FIFO, rates under its own (port_options.adaptive_sync; off) */
    int draw_distance;     /* the opt-in longer view: PORT_DRAW_DISTANCE_ (port_options.draw_distance) */
    int draw_distance_sky; /* with it, the sky's fog pushed out too (port_options.draw_distance_sky) */
    int native_scale;      /* the renderer's resolution, 1 to 4 times the PS2's (port_options.native_scale) */
    int native_widescreen; /* with widescreen, the renderer's picture drawn wider (port_options.native_widescreen) */
    int antialias;         /* the picture's anti-aliasing: PORT_AA_*, port/antialias.h (port_options.antialias) */
    int native_lod;        /* the renderer's mipmap levels: 0 ps2, 1 scale, 2 full (port_options.native_lod) */
    int native_aniso;      /* the renderer's anisotropic filtering: 1 off, 2 to 16 (port_options.native_aniso) */
    int native_2d;         /* at a larger scale, the renderer's 2D: 0 ps2, 1 smooth (port_options.native_2d) */
    int font;              /* the game's font: 0 ps2, 1 sharp (port_options.font) */
    int glyphs;            /* the controller's buttons the menus show: GSN_GLYPHS_* (port_options.glyphs) */
    int native_layer_z;    /* the renderer's Z: 0 ps2, 1 tolerant (port_options.native_layer_z) */
    int native_draw;       /* native draw, the whole path: 0 off (the PS2 path), 1 every accepted kind
                              (port_options.native_draw = PORT_ND_ACCEPTED; docs/port/NATIVE_DRAW.md) */
    int native_sky;        /* the native sky: PORT_SKY_PS2 or PORT_SKY_MODERN (port_options.native_sky) */
    int reflection_clip;   /* the water's reflection cut at the water: 1 on, 0 the PS2's (port_options.reflection_clip) */
    int arachnophobia;     /* the spiders drawn as a picture of a puppy, and silent (port_options.arachnophobia; off) */
    int presenter;         /* how the picture reaches the window, from the next start: PORT_PRESENTER_ */
    int scene_depth;       /* the scene renderer's depth, from the next start: PORT_SCENE_DEPTH_ */
    /* Audio */
    int volume;            /* 0 to 100 */
    int mute;
    /* Mods */
    float game_speed;      /* the whole game's clock, this many times the host's: PORT_GAME_SPEED_LOW to
                              PORT_GAME_SPEED_HIGH, in quarters (port_options.game_speed;
                              changed while the game runs, from the next vblank, and only while the
                              game simulates: the menus, the pauses and the cinematics keep 1x) */
    int myus_necklace;     /* the effect of Myu's Necklace, always (port_options.myus_necklace) */
    int no_hit_jolt;       /* a hard hit does not throw the view down (port_options.no_hit_jolt) */
    int door_speed;        /* doors run their opening and closing animation this many times a game frame, 1 (the
                              PS2's) to 8 (port_door_speed; 1, the PS2's, by default) */
    int auto_loot_gold;    /* the gold an enemy drops when the player kills it goes into his purse at once, with the
                              pickup's notice (port_auto_loot_gold; off by default) */
    int equipped_mark;     /* the shops' and the smith's lists show " (E)" after what is equipped (port_equipped_mark;
                              on by default) */
    int item_categories;   /* the menu's Item line lists categories first (port_item_categories; off by default) */
    int detailed_notices;  /* notices say what changed (port_detailed_notices; off by default) */
    int attack_tracking;   /* an enemy's attack turns at you this much faster before it strikes, in hundredths, or
                              PORT_ATTACK_TRACKING_AUTO (port_attack_tracking_scale; 100, the PS2's, by default) */
    int sidestep_room;     /* the percent of the PS2's room to sidestep an enemy's attack that its wind-up's turning
                              leaves (game/attack_tracking.h; 100, the PS2's, by default) */
    int smith_jobs;        /* the smith's Receive lists every item he holds, with the time left (port_smith_jobs; off by default) */
    int instant_smith;     /* the smith restores and upgrades at once, for gold in place of the wait (port_instant_smith; off by default) */
    /* The overlay */
    int pause_when_open;
    int show_fps;
    float ui_scale;        /* the overlay's size, 0.75 to 2 */
    int save_slot;         /* the slot the Save states page has chosen */
    int quick_slot;        /* the slot of the quick save and quick load keys (port/include/port/quicksave.h) */
    int cheats_shown;      /* the player menu shows its Cheats tab; clicking the Holyland logo five times shows or
                              hides it (port/ui/player_ui.cpp; off by default) */
    char language[4];      /* which of the disc's languages to play, from the next start: "fr" ("": the system's, else
                              English; port_options.language, port/include/port/disc_release.h) */
    int setup_version;     /* the first-start setup's version the player last went through (port/ui/setup_model.hpp's
                              SETUP_VERSION); below it, the setup shows at the next start. 0 (absent): never seen */
} PortSettings;
extern PortSettings port_settings;

/* (main) Reads settings.json, unless the run is headless or plays a pad script, and puts its values
   into port_options where the command line left them alone. Writes it back at exit if changed. */
void port_settings_load(void);
/* 1 when settings.json was read (a run with a window and no pad script) */
int port_settings_active(void);
/* 1 when there was a settings.json to read at the start (the player has settings of their own), 0 on a first start */
int port_settings_found(void);
/* Something changed: written a second after the last change, and at exit */
void port_settings_changed(void);
/* (once a vblank, the game's thread) writes settings.json if it changed a while ago */
void port_settings_poll(void);
void port_settings_save(void);
/* The user's data folder: KF4_DATA_DIR, else %APPDATA%\holyland on Windows, $XDG_DATA_HOME/holyland
   (or ~/.local/share/holyland) elsewhere (port/include/port/data_dir.h). Made when first written to. */
const char *port_data_dir(void);
/* settings.json's path */
const char *port_settings_path(void);
/* Puts the audio settings into the sound output (port_audio_set_volume) */
void port_settings_apply_audio(void);
/* Puts the display settings into the window: its size, full screen, vsync (port/platform/video.c) */
void port_video_apply_settings(void);
/* Whether the window is full screen: the setting, or this run's start in RecompLauncher's Big Picture mode
   (RECOMPLAUNCHER_MODE=bigpicture), which settings.json never keeps (port/platform/video.c) */
int port_video_fullscreen(void);
/* The player's choice (F11, the menu): the setting, put into the window; Big Picture's start no longer counts */
void port_video_set_fullscreen(int on);

#ifdef __cplusplus
}
#endif

#endif
