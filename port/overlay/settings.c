/* settings.json (port/include/port/settings.h): the player's settings, in the user's data folder.

     {
       "version":  3,
       "display":  {"window_height": 896, "window_width": 0, "fullscreen": false, "aspect": "4:3", "vsync": false, "smooth": true,
                    "deinterlace": true, "progressive": true, "anti_blur": true, "adapt_width": true,
                    "whole_frame": true, "seamless_scroll": true, "flicker_filter": false, "interlaced_menus": false,
                    "screen_shader": "off", "crt_mask": 1, "crt_curvature": false, "crt_scanlines": 72,
                    "crt_brightness": 100,
                    "retro_pixels": 1, "retro_bits": 5, "retro_dither": 2, "retro_dither_amount": 100,
                    "retro_gray": false, "retro_tint": 0, "retro_gamma": 100, "retro_contrast": 100,
                    "retro_saturation": 100, "retro_scanlines": 0, "retro_curvature": false, "retro_vignette": 0,
                    "retro_brightness": 100, "retro_vhs_chroma": 0, "retro_vhs_wobble": 0,
                    "retro_vhs_noise": 0, "retro_vhs_cut": 0, "retro_vhs_slip": 0, "retro_vhs_bars": 0,
                    "widescreen": "off", "widescreen_hud": "corner", "fov": 64, "frame_rate": 30, "tearing": false,
                    "adaptive_sync": false,
                    "draw_distance": "1", "draw_distance_sky": "ps2",
                    "native_scale": "auto", "native_widescreen": true, "antialias": "off", "native_lod": "scale",
                    "native_aniso": 1, "native_2d": "smooth", "font": "ps2", "glyphs": "auto",
                    "native_layer_z": "tolerant", "native_draw": "on", "native_sky": "ps2",
                    "reflection_clip": true, "arachnophobia": false,
                    "presenter": "vulkan", "scene_depth": "high"},
       "audio":    {"volume": 100, "mute": false},
       "controls": {"mouse_sensitivity": 1.0, "invert_y": false,
                    "instant_mouse_look": false, "twin_stick": false, "stick_turn_speed": 100,
                    "invert_stick_x": false, "invert_stick_y": false,
                    "instant_wasd_accel": false, "controller_layout": "original", "trigger_press": 50,
                    "menu_mouse": ["cross", "circle", "cross"],
                    "bindings": {"square": ["key:Space", "mouse:left", "pad:x"]}},
       "mods":     {"game_speed": 1, "door_speed": 1, "myus_necklace": false, "no_hit_jolt": false, "auto_loot_gold": false,
                    "equipped_mark": false, "item_categories": false, "detailed_notices": false, "instant_smith": false,
                    "smith_jobs": false,
                    "attack_tracking": 0, "sidestep_room": 100, "hud_fade": "off"},
       "game":     {"language": "fr"},
       "overlay":  {"pause_when_open": false, "show_fps": false, "scale": 1.0, "save_slot": 0, "quick_slot": 0,
                    "cheats_shown": false, "setup_version": 1}
     }

   The defaults are the original game's: every addition (the mods, the controls' and the picture's) off until the
   player turns it on, here or with a preset of the first-start setup (port/ui/setup_pages.cpp).

   "bindings" holds only the actions that differ from their defaults (port/sdk/controls.c), each as its
   three slots: two keys or mouse buttons, and a controller button. Until November 2026 there were two
   layouts, "layout": "ps2" or "verdite", each with its own table ("bindings": {"ps2": {...}, "verdite":
   {...}}): such a file's changes in the layout it used are read into the one table, and the next save
   writes the new form without "layout" (or the gone "menu_side_keys"). Other keys this version does not
   know are kept as they are.

   A missing or empty file means the defaults, written out at once. A file that is not valid JSON is moved to
   settings.json.bad (in place of an older one) and the defaults are used and written the same way, so the player's
   text is kept and the menu's changes are saved again. A file that is there but cannot be read whole (another
   program holds it), or a broken one that cannot be moved, means the defaults for this run and is never written
   over.

   "version" is the file's: 2 from stage 4 (docs/port/STEP3.md), when the Vulkan presenter became the
   default. Every save writes every setting out, so a file from before (no "version") says
   "presenter": "sdl" whether the player chose it or never looked: there that value is read as the old
   default, and the new one is used (and the file written again, as version 2). A file from before that
   says "vulkan" is kept as it is; from version 2 on, "sdl" is the player's choice and kept too. A
   "renderer" key from any version is ignored and left in the file.

   3 from October 2026, when "native_scale" got "auto" (port_gs_native_scale: the picture drawn about as
   tall as the window shows it) and it and "native_widescreen": true became the defaults. A file from
   before says "native_scale": 1 and "native_widescreen": false whether the player chose them or not:
   there the two are read as the new defaults. Other scales, and native widescreen on, are kept. */
#define SETTINGS_VERSION 3
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#endif

#include "cJSON.h"
#include "port/antialias.h"
#include "port/screen_shader.h"
#include "port/widescreen.h"
#include "port/audio.h"
#include "port/automap.h"
#include "port/file_replace.h"
#include "port/hands.h"
#include "port/hud_fade.h"
#include "port/controls.h"
#include "port/controller_layouts.h"
#include "port/scene_depth.h"
#include "port/data_dir.h"
#include "port/disc_release.h"
#include "port/twin_stick.h"
#include "port/walk_keys.h"
#include "port/host.h"
#include "port/platform.h"
#include "port/settings.h"
#include "port/mods.h"
#include "port/stats.h"

PortSettings port_settings = {
    .window_height = 896,
    .smooth = 1,
    .scaling = PORT_SCALING_BEST,
    .sharpen = 0,
    .screen_shader = PORT_SCREEN_OFF,
    .crt_mask = PORT_CRT_MASK_APERTURE,
    .crt_curvature = 0,
    .crt_scanlines = 72,
    .crt_brightness = 100,
    .retro_pixels = 1,
    .retro_bits = 5,
    .retro_dither = PORT_RETRO_DITHER_BAYER4,
    .retro_dither_amount = 100,
    .retro_gray = 0,
    .retro_tint = PORT_RETRO_TINT_NONE,
    .retro_gamma = 100,
    .retro_contrast = 100,
    .retro_saturation = 100,
    .retro_scanlines = 0,
    .retro_curvature = 0,
    .retro_vignette = 0,
    .retro_brightness = 100,
    .retro_vhs_chroma = 0,
    .retro_vhs_wobble = 0,
    .retro_vhs_noise = 0,
    .retro_vhs_cut = 0,
    .retro_vhs_slip = 0,
    .retro_vhs_bars = 0,
    .deinterlace = 1,
    .progressive = 1,
    .anti_blur = 1,
    .adapt_width = 1,
    .whole_frame = 1,
    .seamless_scroll = 1,
    .frame_rate = 30,
    .door_speed = 1,
    .equipped_mark = 0,
    .item_categories = 0,
    .detailed_notices = 0,
    .instant_smith = 0,
    .smith_jobs = 0,
    .attack_tracking = PORT_ATTACK_TRACKING_AUTO, /* (1x with a controller at the game's turn speed) */
    .sidestep_room = 100,   /* (the PS2's) */
    .fov = 64,
    .game_speed = 1.f,
    .volume = 100,
    .ui_scale = 1.0f,
    .presenter = PORT_PRESENTER_VULKAN,
    .native_lod = 1, /* GSN_LOD_SCALE */
    .native_scale = 0, /* auto */
    .native_widescreen = 1,
    .native_aniso = 1,
    .antialias = PORT_AA_OFF,
    .native_2d = 1, /* GSN_2D_SMOOTH */
    .font = 0,      /* GSN_FONT_PS2: the disc's */
    .glyphs = PORT_GLYPHS_AUTO, /* what the player used last */
    .native_layer_z = 1, /* GSN_LAYER_Z_TOLERANT */
    .native_draw = 1, /* on: PORT_ND_ACCEPTED */
    .native_sky = PORT_SKY_PS2,
    .reflection_clip = 1,
};

/* (the doors' animation: src/game/map_object/door.c, via port/host.h) */
int port_door_speed(void) {
    int speed = port_options.door_speed;

    return speed >= 2 && speed <= 8 ? speed : 1;
}

/* (the game's gold drop: game/item/gold.c, via port/host.h) */
int port_auto_loot_gold(void) {
    return port_options.auto_loot_gold != 0;
}

/* (the shops' and the smith's lists: src/game/ui/trade.c, via port/host.h) */
int port_equipped_mark(void) {
    return port_options.equipped_mark != 0;
}

/* (the menu's Item line: src/game/ui/menu_screens.c, via port/host.h) */
int port_item_categories(void) {
    return port_options.item_categories != 0;
}

/* (the notices: src/game/ui/message.c, via port/host.h) */
int port_detailed_notices(void) {
    return port_options.detailed_notices != 0;
}

/* (the smith's screens: game/ui/trade.c, via port/host.h) */
int port_instant_smith(void) {
    return port_options.instant_smith != 0;
}

/* (the smith's Receive list: game/ui/trade.c, via port/host.h) */
int port_smith_jobs(void) {
    return port_options.smith_jobs != 0;
}

static int active; /* 1: settings.json is read and written; 2: read, but never written over (it could not be read) */
static int found; /* a settings.json was there to read */
static cJSON *document;
static int dirty;
static double dirty_since;

/* ---- The data folder -------------------------------------------------------------------------- */
static const char *read_env(const char *name) {
    return getenv(name);
}

const char *port_data_dir(void) {
    static char path[1024];

    if (path[0] == 0 && !data_dir_resolve(data_dir_this_system(), read_env, path, sizeof(path))) {
        PORT_FATAL("the data folder's path is too long (KF4_DATA_DIR, APPDATA or HOME)");
    }
    return path;
}

const char *port_settings_path(void) {
    static char path[1100];

    if (path[0] == 0) {
        snprintf(path, sizeof(path), "%s/settings.json", port_data_dir());
    }
    return path;
}

/* Makes the folder and the ones above it */
static void make_folders(const char *folder) {
    char path[1024];
    size_t i;

    snprintf(path, sizeof(path), "%s", folder);
    for (i = 1; path[i] != 0; i++) {
        if (path[i] == '/' || path[i] == '\\') {
            char c = path[i];

            if (path[i - 1] == ':') {
                continue; /* C:\ */
            }
            path[i] = 0;
#ifdef _WIN32
            _mkdir(path);
#else
            mkdir(path, 0755);
#endif
            path[i] = c;
        }
    }
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

/* ---- Reading ---------------------------------------------------------------------------------- */
static int read_bool(const cJSON *object, const char *key, int fallback) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);

    return cJSON_IsBool(item) ? cJSON_IsTrue(item) : fallback;
}

static double read_number(const cJSON *object, const char *key, double fallback, double low, double high) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);
    double value = cJSON_IsNumber(item) ? item->valuedouble : fallback;

    return value < low ? low : value > high ? high : value;
}

static const char *read_string(const cJSON *object, const char *key) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, key);

    return cJSON_IsString(item) ? item->valuestring : NULL;
}

static int action_from_id(const char *id) {
    int action;

    for (action = 0; id != NULL && action < ACTION_COUNT; action++) {
        if (strcmp(id, port_controls_action_id(action)) == 0) {
            return action;
        }
    }
    return -1;
}

/* one table of bindings: {"cross": ["key:E", "mouse:middle", "pad:a"], ...} */
static void read_bindings(const cJSON *table) {
    const cJSON *entry;

    cJSON_ArrayForEach(entry, table) {
        int action = action_from_id(entry->string);
        int slot;

        if (action < 0 || !cJSON_IsArray(entry)) {
            fprintf(stderr, "[settings] controls: no action called \"%s\"\n", entry->string);
            continue;
        }
        for (slot = 0; slot < BINDING_SLOTS; slot++) {
            const cJSON *item = cJSON_GetArrayItem(entry, slot);
            int binding;

            if (cJSON_IsString(item) && port_controls_binding_parse(item->valuestring, &binding)) {
                port_controls_bind(action, slot, binding);
            } else if (item != NULL) {
                fprintf(stderr, "[settings] controls: %s: not a key or button\n", entry->string);
            }
        }
    }
}

static int controls_migrated; /* the file has the controls of before November 2026: written again in the new form */

static void read_controls(const cJSON *controls) {
    const cJSON *bindings = cJSON_GetObjectItemCaseSensitive(controls, "bindings");
    const cJSON *menu = cJSON_GetObjectItemCaseSensitive(controls, "menu_mouse");
    const cJSON *ps2 = cJSON_GetObjectItemCaseSensitive(bindings, "ps2");
    const cJSON *verdite = cJSON_GetObjectItemCaseSensitive(bindings, "verdite");
    int i;

    port_controls_set_mouse(read_number(controls, "mouse_sensitivity", 1.0, 0.05, 10.0),
                            read_bool(controls, "invert_y", 0));
    port_controls_set_mouse_lead(read_bool(controls, "instant_mouse_look", 0));
    port_twin_stick_set(read_bool(controls, "twin_stick", 0));
    port_twin_stick_set_view_speed((int)read_number(controls, "stick_turn_speed", PORT_TWIN_STICK_VIEW_SPEED_MIN,
                                                    PORT_TWIN_STICK_VIEW_SPEED_MIN, PORT_TWIN_STICK_VIEW_SPEED_MAX));
    port_right_stick_set_invert_x(read_bool(controls, "invert_stick_x", 0));
    port_right_stick_set_invert_y(read_bool(controls, "invert_stick_y", 0));
    port_walk_keys_set_instant(read_bool(controls, "instant_wasd_accel", 0));
    port_controls_set_layout(controller_layout_from_id(read_string(controls, "controller_layout"))); /* (-1: Original) */
    port_controls_set_trigger_press((int)read_number(controls, "trigger_press", PORT_TRIGGER_PRESS_DEFAULT,
                                                     PORT_TRIGGER_PRESS_MIN, PORT_TRIGGER_PRESS_MAX));
    for (i = 0; i < 3 && cJSON_IsArray(menu); i++) {
        const cJSON *item = cJSON_GetArrayItem(menu, i);

        if (cJSON_IsString(item)) {
            port_controls_set_menu_mouse(i, strcmp(item->valuestring, "none") == 0 ? -1
                                                                                     : action_from_id(item->valuestring));
        }
    }
    if (cJSON_IsObject(ps2) || cJSON_IsObject(verdite)) {
        /* (before November 2026) a table for each layout: the changes in the one that was used */
        const char *layout = read_string(controls, "layout");

        read_bindings(layout != NULL && strcmp(layout, "verdite") == 0 ? verdite : ps2);
        controls_migrated = 1;
    } else {
        read_bindings(bindings);
    }
}

/* 1 when the file held nothing but spaces and line ends (emptied by hand, or by a crash as it was written) */
static int blank(const char *text, long size) {
    long i;

    for (i = 0; i < size; i++) {
        if (text[i] != ' ' && text[i] != '\t' && text[i] != '\r' && text[i] != '\n') {
            return 0;
        }
    }
    return 1;
}

int port_settings_active(void) {
    return active;
}

int port_settings_found(void) {
    return found;
}

void port_settings_load(void) {
    PortSettings *s = &port_settings;
    const cJSON *display;
    const cJSON *audio;
    const cJSON *overlay;
    const char *aspect;
    int version;
    int migrated = 0;
    const char *path;
    const char *start;
    char *text = NULL;
    long size = -1;
    int unread = 0; /* the file is there, but could not be read whole */
    int fresh = 0;  /* no settings of the player's to keep: the defaults are written */
    FILE *file;

#ifdef KF4_HAVE_SDL
    /* KF4_READ_SETTINGS=1: a run with a pad script reads settings.json too, in its window on the screen (tests of
       speed and GPU memory as the owner plays; CLAUDE.md, "Testing graphics") */
    active = (!port_options.headless && port_options.input == NULL) || getenv("KF4_OVERLAY_SHOT") != NULL ||
             getenv("KF4_READ_SETTINGS") != NULL; /* (headless too: a recording replayed with the player's settings) */
#endif
    if (!active) {
        return;
    }
    path = port_settings_path();
    errno = 0;
    file = fopen(path, "rb");
    if (file != NULL) {
        found = 1;
        if (fseek(file, 0, SEEK_END) == 0) {
            size = ftell(file);
        }
        if (size < 0 || fseek(file, 0, SEEK_SET) != 0) {
            unread = 1;
        } else {
            text = calloc(1, (size_t)size + 1);
            if (text == NULL || (size > 0 && fread(text, 1, (size_t)size, file) != (size_t)size)) {
                unread = 1;
            }
        }
        fclose(file);
    } else if (errno == ENOENT) {
        fresh = 1;
    } else {
        found = 1; /* there, but not ours to open: another program holds it, or its permissions keep us out */
        unread = 1;
    }
    start = text;
    if (start != NULL && (unsigned char)start[0] == 0xEF && (unsigned char)start[1] == 0xBB &&
        (unsigned char)start[2] == 0xBF) {
        start += 3; /* a text editor's UTF-8 mark, which cJSON does not skip */
    }
    document = start != NULL && !unread ? cJSON_Parse(start) : NULL;
    if (!cJSON_IsObject(document)) {
        cJSON_Delete(document);
        document = cJSON_CreateObject();
        if (unread) {
            /* what could not be read is not known to be broken: never written over */
            fprintf(stderr, "[settings] cannot read %s: the defaults are used, and the file is left as it is\n",
                    path);
            active = 2;
        } else if (!fresh && blank(text, size)) {
            fprintf(stderr, "[settings] %s is empty: the defaults are used and written to it\n", path);
            found = 0;
            fresh = 1;
        } else if (!fresh) {
            char aside[1200];

            /* the player's text is kept beside it, and the game goes on as on a first start, so the menu's changes
               are saved again (until December 2026 a broken file was left alone and nothing was ever saved) */
            snprintf(aside, sizeof(aside), "%s.bad", path);
            if (port_replace_file(path, aside)) {
                fprintf(stderr, "[settings] %s is not valid JSON: moved to %s, and the defaults are used and saved\n",
                        path, aside);
                found = 0;
                fresh = 1;
            } else {
                fprintf(stderr, "[settings] %s is not valid JSON and cannot be moved to %s: the defaults are used, "
                                "and the file is left as it is\n",
                        path, aside);
                active = 2;
            }
        }
    }
    free(text);

    version = (int)read_number(document, "version", 1, 1, 1000000);
    display = cJSON_GetObjectItemCaseSensitive(document, "display");
    /* the first settings files kept a multiple of 448 */
    s->window_height = (int)read_number(display, "window_scale", s->window_height / 448, 1, 4) * 448;
    s->window_height = (int)read_number(display, "window_height", s->window_height, 448, 4320);
    s->window_width = (int)read_number(display, "window_width", s->window_width, 0, 7680);
    if (s->window_width > 0 && s->window_width < 640) {
        s->window_width = 640; /* (0: from the height; a few pixels across was a window nobody could see) */
    }
    s->fullscreen = read_bool(display, "fullscreen", s->fullscreen);
    aspect = read_string(display, "aspect");
    if (aspect != NULL) {
        s->aspect = strcmp(aspect, "stretch") == 0 ? ASPECT_STRETCH : ASPECT_4_3;
    }
    s->vsync = read_bool(display, "vsync", s->vsync);
    s->smooth = read_bool(display, "smooth", s->smooth);
    {
        /* "scaling": "sharp", "smooth" or "best"; files from before it had "smooth" alone: true is now
           the best scaling (the presenter's own filter), false sharp pixels as before */
        const char *scaling = read_string(display, "scaling");

        if (scaling != NULL) {
            s->scaling = strcmp(scaling, "sharp") == 0    ? PORT_SCALING_SHARP
                         : strcmp(scaling, "smooth") == 0 ? PORT_SCALING_SMOOTH
                                                          : PORT_SCALING_BEST;
        } else {
            s->scaling = s->smooth ? PORT_SCALING_BEST : PORT_SCALING_SHARP;
        }
        s->smooth = s->scaling != PORT_SCALING_SHARP;
        s->sharpen = (float)read_number(display, "sharpen", s->sharpen, 0, 1);
    }
    s->deinterlace = read_bool(display, "deinterlace", s->deinterlace);
    s->progressive = read_bool(display, "progressive", s->progressive);
    s->anti_blur = read_bool(display, "anti_blur", s->anti_blur);
    s->adapt_width = read_bool(display, "adapt_width", s->adapt_width);
    s->whole_frame = read_bool(display, "whole_frame", s->whole_frame);
    s->seamless_scroll = read_bool(display, "seamless_scroll", s->seamless_scroll);
    s->flicker_filter = read_bool(display, "flicker_filter", s->flicker_filter);
    s->interlaced_menus = read_bool(display, "interlaced_menus", s->interlaced_menus);
    {
        /* "screen_shader": a shader's name (port/include/port/screen_shader.h); an unknown name leaves it */
        int shader = port_screen_shader_from_name(read_string(display, "screen_shader"));
        if (shader >= 0) {
            s->screen_shader = shader;
        }
    }
    s->crt_mask = (int)read_number(display, "crt_mask", s->crt_mask, 0, PORT_CRT_MASK_COUNT - 1);
    s->crt_curvature = read_bool(display, "crt_curvature", s->crt_curvature);
    s->crt_scanlines = (int)read_number(display, "crt_scanlines", s->crt_scanlines, 0, 100);
    s->crt_brightness = (int)read_number(display, "crt_brightness", s->crt_brightness, 100, 200);
    s->retro_pixels = (int)read_number(display, "retro_pixels", s->retro_pixels, 1, 8);
    s->retro_bits = (int)read_number(display, "retro_bits", s->retro_bits, 1, 8);
    s->retro_dither = (int)read_number(display, "retro_dither", s->retro_dither, 0, PORT_RETRO_DITHER_COUNT - 1);
    s->retro_dither_amount = (int)read_number(display, "retro_dither_amount", s->retro_dither_amount, 0, 100);
    s->retro_gray = read_bool(display, "retro_gray", s->retro_gray);
    s->retro_tint = (int)read_number(display, "retro_tint", s->retro_tint, 0, PORT_RETRO_TINT_COUNT - 1);
    s->retro_gamma = (int)read_number(display, "retro_gamma", s->retro_gamma, 50, 200);
    s->retro_contrast = (int)read_number(display, "retro_contrast", s->retro_contrast, 50, 200);
    s->retro_saturation = (int)read_number(display, "retro_saturation", s->retro_saturation, 0, 200);
    s->retro_scanlines = (int)read_number(display, "retro_scanlines", s->retro_scanlines, 0, 100);
    s->retro_curvature = read_bool(display, "retro_curvature", s->retro_curvature);
    s->retro_vignette = (int)read_number(display, "retro_vignette", s->retro_vignette, 0, 100);
    s->retro_brightness = (int)read_number(display, "retro_brightness", s->retro_brightness, 100, 200);
    s->retro_vhs_chroma = (int)read_number(display, "retro_vhs_chroma", s->retro_vhs_chroma, 0, 8);
    s->retro_vhs_wobble = (int)read_number(display, "retro_vhs_wobble", s->retro_vhs_wobble, 0, 100);
    s->retro_vhs_noise = (int)read_number(display, "retro_vhs_noise", s->retro_vhs_noise, 0, 100);
    s->retro_vhs_cut = (int)read_number(display, "retro_vhs_cut", s->retro_vhs_cut, 0, 100);
    s->retro_vhs_slip = (int)read_number(display, "retro_vhs_slip", s->retro_vhs_slip, 0, 100);
    s->retro_vhs_bars = (int)read_number(display, "retro_vhs_bars", s->retro_vhs_bars, 0, 100);
    {
        /* a shape's name (port/include/port/widescreen.h), or from before the shapes true (16:9) or false */
        const cJSON *wide = cJSON_GetObjectItemCaseSensitive(display, "widescreen");
        int shape = cJSON_IsString(wide) ? port_shape_from_name(wide->valuestring) : -1;

        if (cJSON_IsBool(wide)) {
            shape = cJSON_IsTrue(wide) ? PORT_SHAPE_16_9 : PORT_SHAPE_4_3;
        }
        if (shape >= 0) {
            s->widescreen = shape;
        }
    }
    s->fov = (int)read_number(display, "fov", s->fov, 30, 120);
    {
        const char *hud = read_string(display, "widescreen_hud");

        if (hud != NULL) {
            int area = port_hud_area_from_name(hud);

            if (area >= 0) {
                s->widescreen_hud = area;
            }
        }
    }
    {
        /* 30 (the PS2's), a number of pictures a second, "monitor" or "unlocked" (PORT_FRAME_RATE_) */
        const char *rate = read_string(display, "frame_rate");

        if (rate != NULL) {
            s->frame_rate = strcmp(rate, "monitor") == 0    ? PORT_FRAME_RATE_MONITOR
                            : strcmp(rate, "unlocked") == 0 ? PORT_FRAME_RATE_UNLOCKED
                                                            : s->frame_rate;
        } else {
            s->frame_rate = (int)read_number(display, "frame_rate", s->frame_rate, 30, PORT_FRAME_RATE_MONITOR - 1);
        }
        s->tearing = read_bool(display, "tearing", s->tearing);
        s->adaptive_sync = read_bool(display, "adaptive_sync", s->adaptive_sync);
    }
    {
        const char *draw_distance = read_string(display, "draw_distance");
        const char *sky = read_string(display, "draw_distance_sky");

        if (draw_distance != NULL && port_draw_distance_parse(draw_distance) >= 0) {
            s->draw_distance = port_draw_distance_parse(draw_distance);
        }
        if (sky != NULL) {
            s->draw_distance_sky = strcmp(sky, "push") == 0;
        }
    }
    {
        const char *scale = read_string(display, "native_scale");

        if (scale != NULL) {
            s->native_scale = strcmp(scale, "auto") == 0 ? 0 : s->native_scale;
        } else {
            s->native_scale = (int)read_number(display, "native_scale", s->native_scale, 0, 4);
        }
        if (version < 3 && s->native_scale == 1) {
            s->native_scale = 0; /* the old default, written out: auto */
            migrated = 1;
        }
    }
    s->native_widescreen = read_bool(display, "native_widescreen", s->native_widescreen);
    if (version < 3 && !s->native_widescreen) {
        s->native_widescreen = 1; /* (as above) */
        migrated = 1;
    }
    {
        /* (native_msaa and native_cutout_aa, of the MSAA the port had until 2026-11-16, are left: not written again) */
        int method = port_antialias_from_name(read_string(display, "antialias"));

        if (method >= 0) {
            s->antialias = method;
        }
    }
    s->native_aniso = (int)read_number(display, "native_aniso", s->native_aniso, 1, 16);
    {
        const char *lod = read_string(display, "native_lod");

        if (lod != NULL) {
            s->native_lod = strcmp(lod, "ps2") == 0 ? 0 : strcmp(lod, "full") == 0 ? 2 : 1;
        }
    }
    {
        const char *flat = read_string(display, "native_2d");

        if (flat != NULL) {
            s->native_2d = strcmp(flat, "ps2") == 0 ? 0 : 1;
        }
    }
    {
        const char *depth = read_string(display, "scene_depth");

        if (depth != NULL) {
            s->scene_depth = port_scene_depth_from_name(depth);
            if (s->scene_depth < 0) {
                s->scene_depth = PORT_SCENE_DEPTH_EXACT;
            }
        }
    }
    if (port_draw_distance_locked()) {
        s->draw_distance = PORT_DRAW_DISTANCE_1; /* (a player build: port/include/port/platform.h) */
    }
    {
        const char *font = read_string(display, "font");

        if (font != NULL) {
            s->font = strcmp(font, "ps2") == 0 ? 0 : 1;
        }
    }
    {
        const char *glyphs = read_string(display, "glyphs");
        int value = glyphs != NULL ? port_glyphs_from_name(glyphs) : -1;

        if (value >= 0) {
            s->glyphs = value;
        }
    }
    {
        const char *layer_z = read_string(display, "native_layer_z");

        if (layer_z != NULL) {
            s->native_layer_z = strcmp(layer_z, "ps2") == 0 ? 0 : 1;
        }
    }
    {
        /* "on": every kind native draw has accepted (PORT_ND_ACCEPTED), "off" the PS2 path */
        const char *native_draw = read_string(display, "native_draw");

        if (native_draw != NULL) {
            s->native_draw = strcmp(native_draw, "on") == 0;
        }
    }
    {
        const char *sky = read_string(display, "native_sky");

        if (sky != NULL) {
            s->native_sky = strcmp(sky, "ps2") == 0 ? PORT_SKY_PS2 : PORT_SKY_MODERN;
        }
    }
    s->reflection_clip = read_bool(display, "reflection_clip", s->reflection_clip);
    s->arachnophobia = read_bool(display, "arachnophobia", s->arachnophobia);
    {
        const char *presenter = read_string(display, "presenter");

        if (presenter != NULL && version < 2 && strcmp(presenter, "sdl") == 0) {
            migrated = 1;
        } else if (presenter != NULL) {
            s->presenter = strcmp(presenter, "vulkan") == 0 ? PORT_PRESENTER_VULKAN : PORT_PRESENTER_SDL;
        }
    }
    audio = cJSON_GetObjectItemCaseSensitive(document, "audio");
    s->volume = (int)read_number(audio, "volume", s->volume, 0, 100);
    s->mute = read_bool(audio, "mute", s->mute);
    read_controls(cJSON_GetObjectItemCaseSensitive(document, "controls"));
    s->myus_necklace = read_bool(cJSON_GetObjectItemCaseSensitive(document, "mods"), "myus_necklace", s->myus_necklace);
    s->door_speed = (int)read_number(cJSON_GetObjectItemCaseSensitive(document, "mods"), "door_speed", s->door_speed, 1, 8);
    s->game_speed = (float)read_number(cJSON_GetObjectItemCaseSensitive(document, "mods"), "game_speed",
        s->game_speed, PORT_GAME_SPEED_LOW, PORT_GAME_SPEED_HIGH);
    s->no_hit_jolt = read_bool(cJSON_GetObjectItemCaseSensitive(document, "mods"), "no_hit_jolt", s->no_hit_jolt);
    s->auto_loot_gold = read_bool(cJSON_GetObjectItemCaseSensitive(document, "mods"), "auto_loot_gold", s->auto_loot_gold);
    s->equipped_mark = read_bool(cJSON_GetObjectItemCaseSensitive(document, "mods"), "equipped_mark", s->equipped_mark);
    s->item_categories = read_bool(cJSON_GetObjectItemCaseSensitive(document, "mods"), "item_categories",
        s->item_categories);
    s->detailed_notices = read_bool(cJSON_GetObjectItemCaseSensitive(document, "mods"), "detailed_notices",
        s->detailed_notices);
    s->instant_smith = read_bool(cJSON_GetObjectItemCaseSensitive(document, "mods"), "instant_smith", s->instant_smith);
    s->smith_jobs = read_bool(cJSON_GetObjectItemCaseSensitive(document, "mods"), "smith_jobs", s->smith_jobs);
    s->attack_tracking = (int)read_number(cJSON_GetObjectItemCaseSensitive(document, "mods"), "attack_tracking",
        s->attack_tracking, 0, 400);
    if (s->attack_tracking != PORT_ATTACK_TRACKING_AUTO && s->attack_tracking < 100) {
        s->attack_tracking = 100; /* (no slower than the PS2's) */
    }
    port_mods_settings_read(cJSON_GetObjectItemCaseSensitive(document, "mod_list")); /* the Mods page's choices */
    s->sidestep_room = (int)read_number(cJSON_GetObjectItemCaseSensitive(document, "mods"), "sidestep_room",
        s->sidestep_room, 0, 100);
    port_stats_settings_read(cJSON_GetObjectItemCaseSensitive(document, "mods")); /* the extended stats mod */
    port_automap_settings_read(cJSON_GetObjectItemCaseSensitive(document, "mods")); /* the automap mod */
    port_hands_settings_read(cJSON_GetObjectItemCaseSensitive(document, "mods")); /* the hands mod */
    port_hud_fade_settings_read(cJSON_GetObjectItemCaseSensitive(document, "mods")); /* the HUD's fade when idle */
    {
        const char *language = read_string(cJSON_GetObjectItemCaseSensitive(document, "game"), "language");
        DiscLanguage known;

        if (language != NULL && disc_language_from_code(language, &known)) {
            snprintf(s->language, sizeof(s->language), "%s", disc_language_code(known));
        }
    }
    overlay = cJSON_GetObjectItemCaseSensitive(document, "overlay");
    s->pause_when_open = read_bool(overlay, "pause_when_open", s->pause_when_open);
    s->show_fps = read_bool(overlay, "show_fps", s->show_fps);
    s->ui_scale = (float)read_number(overlay, "scale", s->ui_scale, 0.75, 2.0);
    s->save_slot = (int)read_number(overlay, "save_slot", s->save_slot, 0, 9);
    s->quick_slot = (int)read_number(overlay, "quick_slot", s->quick_slot, 0, 9);
    s->cheats_shown = read_bool(overlay, "cheats_shown", s->cheats_shown);
    s->setup_version = (int)read_number(overlay, "setup_version", s->setup_version, 0, 1000000);

    /* the command line wins for this run: a switch it turned off stays off */
    if (port_options.deinterlace) {
        port_options.deinterlace = s->deinterlace;
    }
    if (port_options.progressive) {
        port_options.progressive = s->progressive;
    }
    if (port_options.anti_blur) {
        port_options.anti_blur = s->anti_blur;
    }
    if (port_options.adapt_width) {
        port_options.adapt_width = s->adapt_width;
    }
    if (port_options.whole_frame) {
        port_options.whole_frame = s->whole_frame;
    }
    if (port_options.seamless_scroll) {
        port_options.seamless_scroll = s->seamless_scroll;
    }
    if (!port_options.flicker_filter_forced) {
        port_options.flicker_filter = s->flicker_filter;
    }
    if (!port_options.interlaced_menus_forced) {
        port_options.interlaced_menus = s->interlaced_menus;
    }
    if (!port_options.widescreen_forced) {
        port_options.widescreen = s->widescreen;
        port_options.widescreen_hud = s->widescreen_hud;
    }
    if (!port_options.fov_forced) {
        port_options.fov = s->fov;
    }
    if (!port_options.game_speed_forced) {
        port_options.game_speed = s->game_speed;
    }
    if (!port_options.myus_necklace_forced) {
        port_options.myus_necklace = s->myus_necklace;
    }
    if (!port_options.no_hit_jolt_forced) {
        port_options.no_hit_jolt = s->no_hit_jolt;
    }
    if (!port_options.door_speed_forced) {
        port_options.door_speed = s->door_speed;
    }
    if (!port_options.auto_loot_gold_forced) {
        port_options.auto_loot_gold = s->auto_loot_gold;
    }
    port_options.equipped_mark = s->equipped_mark; /* (no command-line switch) */
    port_options.item_categories = s->item_categories; /* (no command-line switch) */
    port_options.detailed_notices = s->detailed_notices; /* (no command-line switch) */
    port_options.instant_smith = s->instant_smith;
    port_options.smith_jobs = s->smith_jobs;
    port_options.attack_tracking = s->attack_tracking; /* (no command-line switch) */
    port_options.sidestep_room = s->sidestep_room; /* (the same) */
    if (!port_options.show_fps_forced) {
        port_options.show_fps = s->show_fps;
    }
    if (!port_options.frame_rate_forced) {
        port_options.frame_rate = s->frame_rate;
    }
    if (!port_options.tearing_forced) {
        port_options.tearing = s->tearing;
    }
    if (!port_options.adaptive_sync_forced) {
        port_options.adaptive_sync = s->adaptive_sync;
    }
    if (!port_options.draw_distance_forced) {
        port_options.draw_distance = s->draw_distance;
    }
    if (!port_options.draw_distance_sky_forced) {
        port_options.draw_distance_sky = s->draw_distance_sky;
    }
    if (!port_options.native_scale_forced) {
        port_options.native_scale = s->native_scale;
    }
    if (!port_options.native_widescreen_forced) {
        port_options.native_widescreen = s->native_widescreen;
    }
    if (!port_options.antialias_forced) {
        port_options.antialias = s->antialias;
    }
    if (!port_options.native_lod_forced) {
        port_options.native_lod = s->native_lod;
    }
    if (!port_options.native_aniso_forced) {
        port_options.native_aniso = s->native_aniso;
    }
    if (!port_options.native_2d_forced) {
        port_options.native_2d = s->native_2d;
    }
    if (!port_options.font_forced) {
        port_options.font = s->font;
    }
    if (!port_options.glyphs_forced) {
        port_options.glyphs = s->glyphs;
    }
    if (!port_options.language_forced && s->language[0] != 0) {
        port_options.language = s->language;
    }
    if (!port_options.native_layer_z_forced) {
        port_options.native_layer_z = s->native_layer_z;
    }
    if (!port_options.native_sky_forced) {
        port_options.native_sky = s->native_sky;
    }
    if (!port_options.reflection_clip_forced) {
        port_options.reflection_clip = s->reflection_clip;
    }
    if (!port_options.arachnophobia_forced) {
        port_options.arachnophobia = s->arachnophobia;
    }
    if (!port_options.presenter_forced) {
        port_options.presenter = s->presenter;
    }
    if (!port_options.scene_depth_forced) {
        port_options.scene_depth = s->scene_depth;
    }
    if (!port_options.native_draw_forced) {
        port_options.native_draw = s->native_draw ? PORT_ND_ACCEPTED : 0;
    }
    port_settings_apply_audio();
    if (fresh) {
        dirty = 1; /* the first run writes the defaults, so the file is there to find */
    }
    if (controls_migrated && active == 1) {
        dirty = 1;
        fprintf(stderr, "[settings] controls: one set of controls now (the layouts are gone); the changed keys kept\n");
    }
    if (migrated && active == 1) {
        dirty = 1;
        fprintf(stderr, "[settings] from an older version: presenter \"%s\" "
                        "(--presenter sdl, or settings.json's display.presenter, goes back)\n",
                s->presenter == PORT_PRESENTER_VULKAN ? "vulkan" : "sdl");
    }
    fprintf(stderr, "[settings] %s%s\n", path, fresh ? " (new)" : "");
    atexit(port_settings_save);
}

void port_settings_apply_audio(void) {
    port_audio_set_volume(port_settings.mute ? 0.0f : (float)port_settings.volume / 100.0f);
}

/* ---- Writing ---------------------------------------------------------------------------------- */
static void put(cJSON *parent, const char *key, cJSON *value) {
    if (cJSON_GetObjectItemCaseSensitive(parent, key) != NULL) {
        cJSON_ReplaceItemInObjectCaseSensitive(parent, key, value);
    } else {
        cJSON_AddItemToObject(parent, key, value);
    }
}

static cJSON *section(const char *key) {
    cJSON *item = cJSON_GetObjectItemCaseSensitive(document, key);

    if (!cJSON_IsObject(item)) {
        item = cJSON_CreateObject();
        put(document, key, item);
    }
    return item;
}

static void write_controls(cJSON *controls) {
    cJSON *bindings = cJSON_CreateObject();
    cJSON *menu = cJSON_CreateArray();
    int action;
    int i;

    cJSON_DeleteItemFromObjectCaseSensitive(controls, "layout");         /* (gone: one table) */
    cJSON_DeleteItemFromObjectCaseSensitive(controls, "menu_side_keys"); /* (gone with the Verdite layout) */
    put(controls, "mouse_sensitivity", cJSON_CreateNumber(port_controls_mouse_sensitivity()));
    put(controls, "invert_y", cJSON_CreateBool(port_controls_mouse_invert()));
    put(controls, "instant_mouse_look", cJSON_CreateBool(port_controls_mouse_lead()));
    put(controls, "twin_stick", cJSON_CreateBool(port_twin_stick_setting()));
    put(controls, "stick_turn_speed", cJSON_CreateNumber(port_twin_stick_view_speed()));
    put(controls, "invert_stick_x", cJSON_CreateBool(port_right_stick_invert_x()));
    put(controls, "invert_stick_y", cJSON_CreateBool(port_right_stick_invert_y()));
    put(controls, "instant_wasd_accel", cJSON_CreateBool(port_walk_keys_instant_setting()));
    put(controls, "controller_layout",
        cJSON_CreateString(controller_layout_id((ControllerLayout)port_controls_layout())));
    put(controls, "trigger_press", cJSON_CreateNumber(port_controls_trigger_press()));
    for (i = 0; i < 3; i++) {
        int menu_action = port_controls_menu_mouse(i);

        cJSON_AddItemToArray(menu, cJSON_CreateString(menu_action < 0 ? "none" : port_controls_action_id(menu_action)));
    }
    put(controls, "menu_mouse", menu);
    for (action = 0; action < ACTION_COUNT; action++) {
        cJSON *slots;
        int slot;

        if (port_controls_is_default(action)) {
            continue;
        }
        slots = cJSON_CreateArray();
        for (slot = 0; slot < BINDING_SLOTS; slot++) {
            char text[64];

            port_controls_binding_text(port_controls_binding(action, slot), text, sizeof(text));
            cJSON_AddItemToArray(slots, cJSON_CreateString(text));
        }
        cJSON_AddItemToObject(bindings, port_controls_action_id(action), slots);
    }
    put(controls, "bindings", bindings);
}

void port_settings_save(void) {
    const PortSettings *s = &port_settings;
    cJSON *display;
    cJSON *audio;
    cJSON *overlay;
    char temporary[1200];
    char *text;
    FILE *file;

    if (!active || !dirty) {
        return;
    }
    dirty = 0;
    if (active == 2) {
        return; /* a file that could not be read, or a broken one that could not be moved aside, is left alone */
    }
    put(document, "version", cJSON_CreateNumber(SETTINGS_VERSION));
    display = section("display");
    put(display, "window_height", cJSON_CreateNumber(s->window_height));
    put(display, "window_width", cJSON_CreateNumber(s->window_width));
    cJSON_DeleteItemFromObjectCaseSensitive(display, "window_scale");
    put(display, "fullscreen", cJSON_CreateBool(s->fullscreen));
    put(display, "aspect", cJSON_CreateString(s->aspect == ASPECT_STRETCH ? "stretch" : "4:3"));
    put(display, "vsync", cJSON_CreateBool(s->vsync));
    put(display, "smooth", cJSON_CreateBool(s->smooth));
    put(display, "scaling", cJSON_CreateString(s->scaling == PORT_SCALING_SHARP    ? "sharp"
                                               : s->scaling == PORT_SCALING_SMOOTH ? "smooth"
                                                                                   : "best"));
    put(display, "sharpen", cJSON_CreateNumber(s->sharpen));
    put(display, "deinterlace", cJSON_CreateBool(s->deinterlace));
    put(display, "progressive", cJSON_CreateBool(s->progressive));
    put(display, "anti_blur", cJSON_CreateBool(s->anti_blur));
    put(display, "adapt_width", cJSON_CreateBool(s->adapt_width));
    put(display, "whole_frame", cJSON_CreateBool(s->whole_frame));
    put(display, "seamless_scroll", cJSON_CreateBool(s->seamless_scroll));
    put(display, "flicker_filter", cJSON_CreateBool(s->flicker_filter));
    put(display, "interlaced_menus", cJSON_CreateBool(s->interlaced_menus));
    put(display, "screen_shader", cJSON_CreateString(port_screen_shader(s->screen_shader) != NULL
                                                         ? port_screen_shader(s->screen_shader)->name
                                                         : port_screen_shader(PORT_SCREEN_OFF)->name));
    put(display, "crt_mask", cJSON_CreateNumber(s->crt_mask));
    put(display, "crt_curvature", cJSON_CreateBool(s->crt_curvature));
    put(display, "crt_scanlines", cJSON_CreateNumber(s->crt_scanlines));
    put(display, "crt_brightness", cJSON_CreateNumber(s->crt_brightness));
    put(display, "retro_pixels", cJSON_CreateNumber(s->retro_pixels));
    put(display, "retro_bits", cJSON_CreateNumber(s->retro_bits));
    put(display, "retro_dither", cJSON_CreateNumber(s->retro_dither));
    put(display, "retro_dither_amount", cJSON_CreateNumber(s->retro_dither_amount));
    put(display, "retro_gray", cJSON_CreateBool(s->retro_gray));
    put(display, "retro_tint", cJSON_CreateNumber(s->retro_tint));
    put(display, "retro_gamma", cJSON_CreateNumber(s->retro_gamma));
    put(display, "retro_contrast", cJSON_CreateNumber(s->retro_contrast));
    put(display, "retro_saturation", cJSON_CreateNumber(s->retro_saturation));
    put(display, "retro_scanlines", cJSON_CreateNumber(s->retro_scanlines));
    put(display, "retro_curvature", cJSON_CreateBool(s->retro_curvature));
    put(display, "retro_vignette", cJSON_CreateNumber(s->retro_vignette));
    put(display, "retro_brightness", cJSON_CreateNumber(s->retro_brightness));
    put(display, "retro_vhs_chroma", cJSON_CreateNumber(s->retro_vhs_chroma));
    put(display, "retro_vhs_wobble", cJSON_CreateNumber(s->retro_vhs_wobble));
    put(display, "retro_vhs_noise", cJSON_CreateNumber(s->retro_vhs_noise));
    put(display, "retro_vhs_cut", cJSON_CreateNumber(s->retro_vhs_cut));
    put(display, "retro_vhs_slip", cJSON_CreateNumber(s->retro_vhs_slip));
    put(display, "retro_vhs_bars", cJSON_CreateNumber(s->retro_vhs_bars));
    put(display, "widescreen", cJSON_CreateString(port_shape_choice(s->widescreen) != NULL
                                                      ? port_shape_choice(s->widescreen)->name
                                                      : port_shape_choice(PORT_SHAPE_4_3)->name));
    put(display, "widescreen_hud", cJSON_CreateString(port_hud_area(s->widescreen_hud) != NULL
                                                          ? port_hud_area(s->widescreen_hud)->name
                                                          : port_hud_area(PORT_HUD_EDGES)->name));
    put(display, "fov", cJSON_CreateNumber(s->fov));
    put(display, "frame_rate", s->frame_rate == PORT_FRAME_RATE_MONITOR    ? cJSON_CreateString("monitor")
                               : s->frame_rate == PORT_FRAME_RATE_UNLOCKED ? cJSON_CreateString("unlocked")
                                                                           : cJSON_CreateNumber(s->frame_rate));
    put(display, "tearing", cJSON_CreateBool(s->tearing));
    put(display, "adaptive_sync", cJSON_CreateBool(s->adaptive_sync));
    put(display, "draw_distance", cJSON_CreateString(port_draw_distance_name(s->draw_distance)));
    put(display, "draw_distance_sky", cJSON_CreateString(s->draw_distance_sky ? "push" : "ps2"));
    put(display, "native_scale", s->native_scale >= 1 ? cJSON_CreateNumber(s->native_scale) : cJSON_CreateString("auto"));
    put(display, "native_widescreen", cJSON_CreateBool(s->native_widescreen));
    put(display, "antialias", cJSON_CreateString(port_antialias(s->antialias) ? port_antialias(s->antialias)->name : "off"));
    put(display, "native_aniso", cJSON_CreateNumber(s->native_aniso));
    put(display, "native_lod", cJSON_CreateString(s->native_lod == 0 ? "ps2" : s->native_lod == 2 ? "full" : "scale"));
    put(display, "native_2d", cJSON_CreateString(s->native_2d == 0 ? "ps2" : "smooth"));
    put(display, "font", cJSON_CreateString(s->font == 0 ? "ps2" : "sharp"));
    put(display, "glyphs", cJSON_CreateString(port_glyphs_name(s->glyphs) ? port_glyphs_name(s->glyphs) : "auto"));
    put(display, "native_layer_z", cJSON_CreateString(s->native_layer_z == 0 ? "ps2" : "tolerant"));
    put(display, "native_draw", cJSON_CreateString(s->native_draw ? "on" : "off"));
    put(display, "native_sky", cJSON_CreateString(s->native_sky == PORT_SKY_PS2 ? "ps2" : "modern"));
    put(display, "reflection_clip", cJSON_CreateBool(s->reflection_clip));
    put(display, "arachnophobia", cJSON_CreateBool(s->arachnophobia));
    put(display, "presenter", cJSON_CreateString(s->presenter == PORT_PRESENTER_VULKAN ? "vulkan" : "sdl"));
    put(display, "scene_depth", cJSON_CreateString(port_scene_depth(s->scene_depth) ? port_scene_depth(s->scene_depth)->name : "high"));
    audio = section("audio");
    put(audio, "volume", cJSON_CreateNumber(s->volume));
    put(audio, "mute", cJSON_CreateBool(s->mute));
    write_controls(section("controls"));
    put(section("mods"), "game_speed", cJSON_CreateNumber(s->game_speed));
    put(section("mods"), "myus_necklace", cJSON_CreateBool(s->myus_necklace));
    put(section("mods"), "no_hit_jolt", cJSON_CreateBool(s->no_hit_jolt));
    put(section("mods"), "door_speed", cJSON_CreateNumber(s->door_speed));
    put(section("mods"), "auto_loot_gold", cJSON_CreateBool(s->auto_loot_gold));
    put(section("mods"), "equipped_mark", cJSON_CreateBool(s->equipped_mark));
    put(section("mods"), "item_categories", cJSON_CreateBool(s->item_categories));
    put(section("mods"), "detailed_notices", cJSON_CreateBool(s->detailed_notices));
    put(section("mods"), "instant_smith", cJSON_CreateBool(s->instant_smith));
    put(section("mods"), "smith_jobs", cJSON_CreateBool(s->smith_jobs));
    put(section("mods"), "attack_tracking", cJSON_CreateNumber(s->attack_tracking));
    port_mods_settings_write(section("mod_list")); /* the Mods page's choices (port/include/port/mods.h) */
    put(section("mods"), "sidestep_room", cJSON_CreateNumber(s->sidestep_room));
    port_stats_settings_write(section("mods")); /* the extended stats mod */
    port_automap_settings_write(section("mods")); /* the automap mod */
    port_hands_settings_write(section("mods")); /* the hands mod */
    port_hud_fade_settings_write(section("mods")); /* the HUD's fade when idle */
    if (s->language[0] != 0) {
        put(section("game"), "language", cJSON_CreateString(s->language));
    }
    overlay = section("overlay");
    put(overlay, "pause_when_open", cJSON_CreateBool(s->pause_when_open));
    put(overlay, "show_fps", cJSON_CreateBool(s->show_fps));
    put(overlay, "scale", cJSON_CreateNumber((double)(int)(s->ui_scale * 100.0f + 0.5f) / 100.0));
    put(overlay, "save_slot", cJSON_CreateNumber(s->save_slot));
    put(overlay, "quick_slot", cJSON_CreateNumber(s->quick_slot));
    put(overlay, "cheats_shown", cJSON_CreateBool(s->cheats_shown));
    put(overlay, "setup_version", cJSON_CreateNumber(s->setup_version));

    text = cJSON_Print(document);
    if (text == NULL) {
        return;
    }
    make_folders(port_data_dir());
    /* written whole, then put in place, so a crash never leaves half a file */
    snprintf(temporary, sizeof(temporary), "%s.new", port_settings_path());
    file = fopen(temporary, "wb");
    if (file == NULL) {
        fprintf(stderr, "[settings] cannot write %s: %s\n", temporary, strerror(errno));
        cJSON_free(text);
        return;
    }
    fputs(text, file);
    fputc('\n', file);
    fclose(file);
    cJSON_free(text);
    if (!port_replace_file(temporary, port_settings_path())) {
        fprintf(stderr, "[settings] cannot replace %s\n", port_settings_path());
        remove(temporary);
    }
}

void port_settings_changed(void) {
    dirty = 1;
    dirty_since = port_wall_seconds();
}

void port_settings_poll(void) {
    if (dirty && port_wall_seconds() - dirty_since > 1.0) {
        port_settings_save();
    }
}
