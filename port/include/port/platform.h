/* The host side of the PC port: what port/platform provides to the rest of port/ (not to the game). */
#ifndef PORT_PLATFORM_H
#define PORT_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

#include "port/widescreen.h"

/* ---- Start-up -------------------------------------------------------------------------------- */

/* Allocates game RAM and resets the scratchpad, register pages and VU0 (port/platform/memory.c). */
void port_memory_init(void);

/* Gives the program's sections their EE addresses (port/platform/ee_address.c). */
void port_address_init(void);

/* The game's main (src/game/main.c, renamed by the build). */
int kf4_game_main(void);

/* What the command line asked for (port/platform/main_host.c). */
typedef struct {
    const char *disc;        /* --disc: the disc image (.iso) or the extracted disc's folder */
    const char *language;    /* --language or the settings' Language: "fr" (NULL or "": the system's, else English) */
    int language_forced;     /* --language was given: the settings leave it alone */
    const char *input;       /* --input: a pad script (port/sdk/libpad.c) instead of SDL */
    const char *log;         /* --log: the per-frame state log ("-" for stderr) */
    const char *host_dir;    /* --host-dir: where host0: files go (default: the current directory) */
    long long frames;        /* --frames: stop after this many vblanks (0: run on) */
    int fast;                /* --fast: do not hold the game to 59.94 vblanks a second */
    /* --game-speed: the game's whole clock, this many times the host's (1, the PS2's, by default; 2: a
       second of the game in half a second of the host, every vblank, timer, animation and control twice
       as fast; the music and sounds play at their own, normal speed). Ignored with --fast, which holds the
       game to no clock at all. Live: the player menu's Game speed and KF4_SET_AT change it while the game
       runs, and the vblank pacing follows it from the next vblank (port/platform/kernel.c). The pictures
       stay at 1x's rate of the host: those over it are not drawn (port_interp_schedule), so that vsync does not
       slow the game. */
    float game_speed;
    int game_speed_forced;   /* --game-speed: this run's, whatever settings.json says */
    int headless;            /* --headless: no SDL at all, and no window */
    int no_gs;               /* --no-gs: draw nothing (the packets are still read) */
    /* --renderer: who draws (port/platform/gs.c). PORT_RENDERER_SCENE, the scene renderer (port/gs/scene/,
       under the PC renderer's shell), is the default and the only one a player gets; PORT_RENDERER_PC is the
       PC renderer it replaces (port/gs/pc/, --renderer pc) and PORT_RENDERER_GS paraLLEl-GS, for comparing
       pictures against (both developers only). gs.c sets it to what started. */
    int renderer;
    /* --presenter: how the picture reaches the window (port/platform/video.c). PORT_PRESENTER_VULKAN,
       the default, a swapchain on the renderer's own device (port/platform/present_vk.cpp), with the
       renderer's picture taken from the GPU as it is; PORT_PRESENTER_SDL through SDL_Renderer (the
       window's when the renderer is not running or the Vulkan one does not start). */
    int presenter;
    int presenter_forced;    /* --presenter: this run's, whatever settings.json says */
    int native_scale;        /* --native-scale: the renderer's render targets, 1 to 4 times the PS2's size,
                                or 0, auto (port_gs_native_scale()) */
    int native_scale_forced;
    /* --native-widescreen: with widescreen on, the render targets wider still
       (port_gs_native_scale_x(), port/platform/gs.c): the 16:9 picture drawn with square pixels
       instead of 640 columns stretched. Off by default; live from the overlay. */
    int native_widescreen;
    int native_widescreen_forced;
    /* --antialias: the picture's anti-aliasing (PORT_AA_*, port/antialias.h: off, the default without a
       settings.json, or fxaa). Live from the overlay. */
    int antialias;
    int antialias_forced;
    /* --native-lod: the mipmap level the renderer reads a texture at (GSN_LOD_*, gsn.h:
       0 ps2, the GS's own, picked for 640x448; 1 scale, the default, finer by log2 of --native-scale,
       which at 1x is the GS's own; 2 full, level 0 at every distance). Live from the overlay. */
    int native_lod;
    int native_lod_forced;
    /* --native-aniso: anisotropic filtering of the renderer's mipmapped textures, the most reads along
       a pixel's footprint (1, off, the default; 2, 4, 8, 16; pcr_set_aniso) */
    int native_aniso;
    int native_aniso_forced;
    /* (prototype) the world's generated normal maps, percent: 0 off (port/gs/scene/normal_map.h). Live from the menu.
       KF4_SCN_NORMALS=<strength> sets it over the settings file. */
    int normal_maps;
    /* (prototype) their light's direction from the game's baked shading. KF4_SCN_NORMALS_SHADING=1 sets it. */
    int normal_maps_shading;
    /* --native-2d: at a --native-scale above 1, the 2D's textures read nearest by the game (the font,
       the HUD, the menus' and title's pictures) read bilinear where magnified (GSN_2D_*,
       gsn.h: 0 ps2, 1 smooth, the default). Nothing at 1x. Live from the overlay. */
    int native_2d;
    int native_2d_forced;
    /* --font: the game's font (GSN_FONT_*, gsn.h: 0 ps2, the disc's, the default; 1 sharp: its English letters
       drawn again from IPA Mincho four times as fine, port/gs/shared/font_sheet.h). The scene renderer's. Live
       from the player menu. */
    int font;
    int font_forced;
    /* --glyphs: the controller's buttons the menus show (GSN_GLYPHS_*, gsn.h: 0 original, the disc's; 1 playstation,
       drawn again sharper; 2 xbox, the Xbox controller's letters; 3 keyboard, the keys they are bound to;
       port/gs/shared/button_pictures.h), or PORT_GLYPHS_AUTO (the default): one of 1 to 3 by what the player used
       last (port_controls_device). The scene renderer's. Live from the player menu. */
    int glyphs;
    int glyphs_forced;
    /* --scene-depth: how the scene renderer keeps the 3D's depth (PORT_SCENE_DEPTH_*, port/scene_depth.h), from the
       next start: it
       chooses the depth's format, shaders and pipelines as the renderer opens. Developers' KF4_SCN_DEPTH=gpu and
       KF4_SCN_SETTLE=0 override it. */
    int scene_depth;
    int scene_depth_forced;
    /* --native-layer-z: how the renderer keeps and tests the 3D's Z (GSN_LAYER_Z_*, gsn.h:
       0 ps2, the GS's whole numbers, the layers blended over a surface failing the test in places and
       surfaces meeting in a sawtooth; 1 tolerant, the default: Z's fraction kept and the layers tested
       within one Z, clean layers and seams). Live from the overlay. */
    int native_layer_z;
    int native_layer_z_forced;
    /* --vu1: who runs the VU1 programs (0x000, 0x280, 0x5A0, 0x700; 0x276 passes packets through;
       port/platform/vu1.c, vu1_hle*.c). PORT_VU1_HLE, the default, computes them directly, with
       the same results as the interpreter to the bit; PORT_VU1_INTERP is the cycle-accurate
       interpreter (and what any other program runs on); PORT_VU1_CHECK runs both and compares them,
       run by run. */
    int vu1;
    /* How the GS's output becomes a PC picture (port/gs/gs_parallel.cpp). Each is on by default and
       turned off by --no-<name>; --ps2-scanout turns them all off (the GS's raw output). */
    int deinterlace;         /* weave the two fields of an interlaced picture into one */
    int progressive;         /* a frame-mode interlaced picture is read whole, not a field at a time */
    int anti_blur;           /* undo the blur of a game that blends its two read circuits */
    int adapt_width;         /* the picture's width follows the game's, not the 640 of the TV */
    int whole_frame;         /* the game draws whole pictures, not fields for an interlaced TV
                                (port_whole_frame(): Game_ShiftScreenByViewTurn is left out, movies
                                are shown in frame mode) */
    int seamless_scroll;     /* the scrolling textures' sprites end on their targets' edges, so the
                                textures repeat without a seam (port_seamless_scroll(); on by default) */
    int interlaced_menus;  /* the screens the game draws as fields shown a field at a time, as a TV
                              shows them, for a CRT (port_whole_fields(); off by default) */
    int interlaced_menus_forced; /* --interlaced-menus: settings.json does not turn it off */
    int flicker_filter;    /* the game's flicker filter is drawn (port_flicker_filter(): each row half
                                the row above, for an interlaced TV); off by default, on with
                                --flicker-filter or --ps2-scanout */
    int flicker_filter_forced;
    /* The opt-in wide picture (port_widescreen(), port/platform/gs.c): PORT_SHAPE_ (port/include/port/widescreen.h),
       PORT_SHAPE_4_3 (off) by default; --widescreen[=SHAPE] or settings.json, live from the player menu. */
    int widescreen;
    int widescreen_forced;   /* --widescreen: this shape for this run whatever settings.json says */
    int widescreen_hud;      /* the HUD's area in the wide picture: PORT_HUD_ (the edges, a middle, centred) */
    /* --fov: the 3D view's horizontal field, in degrees at 4:3 (64, the game's own, by default; wider
       sees more at the sides, narrower zooms in). The game scales its projection by port_fov_scale(),
       and widescreen widens it further. Live from the settings. */
    int fov;
    int fov_forced;
    /* The opt-in higher frame rates (port_frame_interp(), port/platform/frame_interp.c): 30 (the
       PS2's: a picture every second vblank in play) by default; 60, 120, 144, 240 (pictures a second)
       or PORT_FRAME_RATE_MONITOR (the window's screen's refresh) with --frame-rate or settings.json,
       live from the overlay. PORT_FRAME_RATE_UNLOCKED: as many as the renderer has time for, each shown at
       the time it shows (port/platform/frame_interp.c), no more than frame_rate_cap a second (0: no cap).
       A fixed rate has no top: any from 30 up to the two names' values, which are far above any rate. */
#define PORT_FRAME_RATE_MONITOR 1000000
#define PORT_FRAME_RATE_UNLOCKED 1000001
/* the most pictures a vblank the schedule holds (port_interp_schedule, gs.c's room): ~7,670 a second, no cap in practice */
#define PORT_INTERP_MOST_A_VBLANK 128
    int frame_rate;
    int frame_rate_cap; /* --frame-rate-cap (developers', test runs): unlocked no faster than this; 0, none, otherwise */
    /* --tearing or settings.json: unlocked's swapchain immediate (tearing, the least latency; a VRR screen's), not
       mailbox (port/platform/present_vk.cpp) */
    int tearing;
    int tearing_forced;
    /* --adaptive-sync or settings.json: a VRR screen's (port/include/port/adaptive_sync.h): the swapchain FIFO at
       every rate, no rate over adaptive_sync_cap_hz, the screen's rate not timed by its refreshes; off by default */
    int adaptive_sync;
    int adaptive_sync_forced;
    /* --present-scaling, --present-sharpen: how the picture is scaled to the window (port_video_scaling,
       port/platform/video.c), this run's whatever settings.json says (-1: the settings'); --dump-present
       WxH: dumps write the picture as a window of that size shows it */
    int present_scaling;
    float present_sharpen;
    /* --screen-shader: the CRT shader this run draws with (port_video_screen_shader), whatever settings.json says
       (-1: the settings') */
    int screen_shader;
    int dump_present_width, dump_present_height;
    int frame_rate_forced;   /* --frame-rate: this run's, whatever settings.json says */
    /* --draw-distance (port_draw_distance(), port/include/port/host.h): how much further the game
       draws, PORT_DRAW_DISTANCE_ (1x, the PS2's, by default); and whether the sky's fog goes out with
       it (draw_distance_sky 1) or stays the PS2's (0, the default). Live from the overlay. */
    int draw_distance;
    int draw_distance_forced; /* --draw-distance: this run's, whatever settings.json says */
    int draw_distance_sky;
    int draw_distance_sky_forced; /* --draw-distance-sky */
    /* The opt-in mods (port/include/port/host.h): off by default, turned on by their switch or
       settings.json, live from the overlay. */
    int myus_necklace;       /* the effect of Myu's Necklace, always (port_myus_necklace()) */
    int myus_necklace_forced; /* --myus-necklace: on for this run whatever settings.json says */
    int no_hit_jolt;         /* a hard hit does not throw the view down (port_no_hit_jolt()) */
    int no_hit_jolt_forced;  /* --no-hit-jolt: on for this run whatever settings.json says */
    /* --door-speed: doors run their opening and closing animation this many times a game frame, 1 (the
       PS2's) to 8 (port_door_speed()); settings.json's mods.door_speed, live from the player menu */
    int door_speed;
    int door_speed_forced; /* --door-speed: this run's, whatever settings.json says */
    /* the gold an enemy drops when the player kills it goes into his purse at once, with the pickup's notice
       (port_auto_loot_gold()); settings.json's mods.auto_loot_gold, off by default */
    int auto_loot_gold;
    int auto_loot_gold_forced; /* --auto-loot-gold: on for this run whatever settings.json says */
    /* the shops' and the smith's lists show " (E)" after what is equipped (port_equipped_mark()); settings.json's
       mods.equipped_mark, off by default (no command-line switch) */
    int equipped_mark;
    /* the menu's Item line lists categories first (port_item_categories()); settings.json's mods.item_categories,
       off by default (no command-line switch) */
    int item_categories;
    /* notices say what changed (port_detailed_notices()); settings.json's mods.detailed_notices, off by default (no
       command-line switch) */
    int detailed_notices;
    /* the smith restores and upgrades at once (port_instant_smith()); settings.json's mods.instant_smith, off by default */
    int instant_smith;
    /* the smith's Receive lists every item he holds, with the time left (port_smith_jobs()); mods.smith_jobs, off by default */
    int smith_jobs;
    /* how much faster an enemy's attack turns at you before it strikes (port_attack_tracking_scale()): in hundredths,
       100 the PS2's, or PORT_ATTACK_TRACKING_AUTO; settings.json's mods.attack_tracking, 100 by default */
    int attack_tracking;
    /* the percent of the PS2's room to sidestep an enemy's attack that its turning leaves while it winds up, 0 to
       100 (game/attack_tracking.h, port/sidestep_room.h); settings.json's mods.sidestep_room, 100 (the PS2's) by
       default */
    int sidestep_room;
    /* The frame-rate counter in the picture's top right corner (port_video_counter_draw): off by
       default, turned on by --show-fps or settings.json, F3 or the player menu's Display tab */
    int show_fps;
    int show_fps_forced;     /* --show-fps: on for this run whatever settings.json says */
    /* --invincible, or the player menu's Cheats tab: no HP lost (port_invincible()); never saved */
    int invincible;
    /* --flash-recorder (port/platform/present_vk.cpp, docs/port/README.md "Debugging"): the Vulkan presenter
       keeps the last flash_seconds of presented pictures in a ring on the GPU, each flash_height rows high
       (its width the picture's shape), for the flash recorder's key (F8); 0 seconds: off. Never saved */
    float flash_seconds;
    int flash_height;
    /* --native-draw (port_native_draw(), port/include/port/host.h; docs/port/NATIVE_DRAW.md): which kinds
       of the game's draws go to the renderer core instead of VU1 and the GS's packets, PORT_ND_* bits (0,
       off, by default: the PS2 path, the game byte for byte as without it). Of the kinds only the switch for the whole path is saved: settings.json's "native_draw",
       on (PORT_ND_ACCEPTED, the default) or off. */
    int native_draw;
    int native_draw_forced; /* --native-draw: this run's, whatever settings.json says */
    /* --native-wave-uvs (port_native_wave_uvs(), port/include/port/host.h): how a native map record's wave
       UVs (flag 0x100) are drawn, PORT_WAVE_UVS_*; never saved. --test-dma-wait (port_test_dma_wait()):
       tests only, the packet chain sent and waited for at once (no race with the next frame's update) */
    int native_wave_uvs;
    int test_dma_wait;
    /* --sky (port_native_sky(), port/include/port/host.h): how the native sky is drawn, PORT_SKY_*; settings.json
       display.native_sky, live from the player menu's Graphics tab */
    int native_sky;
    int native_sky_forced; /* --sky: this run's, whatever settings.json says */
    /* --reflection-clip (port_reflection_clip(), port/include/port/host.h): the mirror image cut at its water, on by
       default; settings.json display.reflection_clip, live from the player menu's Graphics tab */
    int reflection_clip;
    int reflection_clip_forced; /* --reflection-clip: this run's, whatever settings.json says */
    /* --arachnophobia (port_arachnophobia(), port/include/port/host.h): the spiders drawn without legs, white, smiling
       and silent; off by default; settings.json display.arachnophobia, live from the player menu's Graphics tab */
    int arachnophobia;
    int arachnophobia_forced; /* --arachnophobia: this run's, whatever settings.json says */
    const char *dump_frames; /* --dump-frames: the vblanks whose picture is written, "N,N,..." */
    const char *dump_dir;    /* --dump-dir: where they go (default: the current directory) */
    const char *saves;       /* --saves: the save folder (port/include/port/save_files.h), or "none" */
    const char *mods;        /* --mods: the mods folder (port/include/port/mods.h), or "none" */
    const char *record_input; /* --record-input: write the live pad as a pad script */
    int clock_fixed;         /* --clock: the disc drive's clock is fixed (clock_fields), not the host's */
    const char *audio_dump;  /* --audio-dump: write the sound as a WAV file */
    int no_audio;            /* --no-audio: no sound device (the sound is still made) */
    int clock_fields[6];     /* year, month, day, hour, minute, second */
    int stats;               /* --stats: print where the controller's time went at exit */
    const char *state_save_at; /* --state-save-at: VBLANK[:SLOT|:FILE],... (port/platform/savestate.c) */
    const char *state_load;    /* --state-load: [VBLANK:]SLOT|FILE */
    const char *quick_save_at; /* --quick-save-at: VBLANK[:SLOT|:FILE],... (port/platform/quicksave.c) */
    const char *quick_load;    /* --quick-load: [VBLANK:]SLOT|FILE */
    const char *teleport;      /* --teleport: [VBLANK:]MAP[:PLACE] (port/platform/teleport.c) */
} PortOptions;
extern PortOptions port_options;

/* --stats: what the DMA controller's thread spent its time on (port_ticks), counted only when
   port_options.stats is set; main_host.c prints it at exit. */
typedef struct {
    uint64_t vu1_ticks;   /* in VU1's run, the GIF hand-offs it made excluded */
    uint64_t gif_ticks;   /* handing GIF packets to the GS (all three paths) */
    uint64_t vsync_ticks; /* the GS's scanouts, with the picture to the window and --dump-frames */
    uint64_t vu1_runs;    /* MSCAL, MSCALF and MSCNT */
    uint64_t vu1_insns;   /* instruction pairs run (or that the HLE did the work of) */
    uint64_t vu1_hle_runs; /* of the runs, those --vu1 hle took */
    uint64_t vu1_hle_ticks; /* and their share of vu1_ticks */
    uint64_t vu1_cycles;  /* VU1's own clock (stalls included): two runs that timed the same agree */
    uint64_t path1_hash;  /* of every packet VU1's XGKICK sent: two runs that drew the same agree */
} PortStats;
extern PortStats port_stats;

/* ---- Fibers (port/platform/fiber.c) ---------------------------------------------------------
   Each EE thread is a fiber of the host's main thread: one runs at a time, and a switch happens
   only where the kernel makes one. */
typedef struct PortFiber PortFiber;

/* The calling host thread as a fiber (the EE's main thread). */
PortFiber *port_fiber_main(void);
/* A fiber that will run entry(arg) when first switched to. entry must not return. */
PortFiber *port_fiber_create(size_t stack_size, void (*entry)(void *), void *arg);
/* Frees a fiber that is not running. */
void port_fiber_delete(PortFiber *fiber);
/* Saves the running fiber in from and runs to. */
void port_fiber_switch(PortFiber *from, PortFiber *to);

#ifdef __APPLE__
/* macOS: gives Granite and SDL the one Vulkan library to load (port/platform/vulkan_library_macos.c); main calls
   it before either loads Vulkan */
void port_vulkan_choose_library(void);
#endif

/* ---- The EE's integer division (port/platform/int_divide.c) --------------------------------
   INT_MIN / -1 gives INT_MIN and remainder 0, as the EE's DIV does, where x86's IDIV traps; a division
   by zero says where it was before the program ends (the PS2 stops there too: ee-gcc's break 7). */
void port_int_divide_init(void);

/* ---- The EE's float unit -------------------------------------------------------------------
   The EE's FPU (COP1) rounds toward zero, reads denormals as zero and flushes results that would be
   one to zero. The EE threads' fibers run with the SSE unit set the same way (MXCSR, which each fiber
   keeps as its own), so the game's float C computes as on the PS2 (docs/port/RULES.md, "PS2 numbers").
   --fpu-round nearest leaves them in the host's IEEE mode (round to nearest, denormals), to compare.
   What is left different: the EE has no infinities or NaNs (an exponent of 255 is a number, a
   result too large is +-0x7FFFFFFF and a division by zero +-0x7FFFFFFF, where SSE gives +-FLT_MAX,
   +-inf or a NaN).
   Host code on the game's fibers that formats or parses numbers runs in the host's mode: the C
   library's printf and strtod round as MXCSR says (UCRT's do). */
#if defined(__aarch64__)
/* arm64 (macOS): the modes are FPCR's. Round toward zero (RMode 3) and FZ, which flushes denormal operands
   and results alike: MXCSR's FTZ and DAZ together. In that rounding a result is tiny before rounding exactly
   when it is after, so where x86 and ARM detect tininess differs nowhere here. FPCR keeps no flags (FPSR has
   them). */
#define PORT_MXCSR_EE 0x01C00000u /* FPCR: round toward zero, flush to zero */
#define PORT_MXCSR_HOST 0u        /* FPCR: round to nearest, denormals */
#define PORT_MXCSR_FLAGS 0u
#else
#define PORT_MXCSR_EE 0xFFC0u   /* exceptions masked, round toward zero, FTZ, DAZ */
#define PORT_MXCSR_HOST 0x1F80u /* exceptions masked, round to nearest */
#define PORT_MXCSR_FLAGS 0x003Fu
#endif
extern int port_fpu_round_nearest; /* --fpu-round nearest */
/* The MXCSR an EE thread's fiber starts with. */
uint32_t port_ee_mxcsr(void);
#if defined(__x86_64__) || defined(__i386__)
#include <xmmintrin.h>
/* Host code that must compute or format in the host's mode: begin returns what end puts back. */
static inline uint32_t port_host_float_begin(void) {
    uint32_t saved = _mm_getcsr();

    _mm_setcsr(PORT_MXCSR_HOST);
    return saved;
}
static inline void port_host_float_end(uint32_t saved) {
    _mm_setcsr(saved);
}
#elif defined(__aarch64__)
/* the same with FPCR (its modes fit in its low word) */
static inline uint32_t port_host_float_begin(void) {
    uint64_t saved;

    __asm__ volatile("mrs %0, fpcr" : "=r"(saved));
    __asm__ volatile("msr fpcr, %0" : : "r"((uint64_t)PORT_MXCSR_HOST));
    return (uint32_t)saved;
}
static inline void port_host_float_end(uint32_t saved) {
    __asm__ volatile("msr fpcr, %0" : : "r"((uint64_t)saved));
}
#else
static inline uint32_t port_host_float_begin(void) {
    return 0;
}
static inline void port_host_float_end(uint32_t saved) {
    (void)saved;
}
#endif

/* ---- The EE kernel and its clock (port/platform/kernel.c) -----------------------------------
   Time is the EE's bus clock (147.456 MHz), counted by the host: it moves only at vblank waits and
   at the calls a game polls in a loop, so the same input gives the same run. */
#define EE_BUS_HZ 147456000u
/* The kernel's first steps, before the game's main runs. */
void port_kernel_init(void);
/* Runs the game's main as the EE's main thread, on a fiber; does not return. */
int port_kernel_run(int (*game_main)(void));
/* The current EE time in bus cycles, and the vblanks so far. */
uint64_t port_ee_cycles(void);
uint64_t port_vblank_count(void);
/* The host's seconds a vblank takes at the game's speed: 1001/60000 with --game-speed 1, half at 2. The
   pictures between and the screen's refreshes are timed in these (port/platform/video.c). */
double port_vblank_wall_seconds(void);
/* The game's side (game/frame_interp.c, at its hook in the patched GameLoop_DrawFrame) marks whether
   the play simulates now: played when the play has the player in control (Quick_WhyNotInPlay), stopped
   while it does not - the game's own pause, an open message, a menu opening, the map or screen fading.
   port_game_speed runs the clock fast only while that mark is recent; no mark at all means the game is
   not drawing frames at all (its thread is held, or a movie's loop runs) and keeps the PS2's 1x.
   The mark is written on the game's thread only; a read a vblank behind costs one vblank of speed. */
void port_clock_played(void);
void port_clock_stopped(void);
/* --game-speed, 1 when unset (port_options.game_speed; at least 0.01); 1 while the game does not
   simulate, whatever the mark says (port/platform/video.c) */
double port_game_speed(void);
/* Waits for the next vblank start (the EE's VSync): other threads run meanwhile. */
void port_vsync(void);
/* Lets time pass for a call the game polls in a loop (cycles of EE time). */
void port_kernel_spend(uint32_t cycles);
/* Runs the interrupt handlers that came due (the DMA controller's ends). Every kernel call does. */
void port_kernel_poll(void);

/* ---- The DMA controller (port/platform/dmac.c) ----------------------------------------------
   A host thread that plays the EE's DMA controller: a channel the game starts (STR set in its
   CHCR) is finished, and its STR cleared, as the hardware would. The transfers reach the GS in the
   order the game started them. */
void port_dmac_start(void);
/* (the game's thread, at every call into the host) Queues the channels the game has started since the
   last call, and wakes the controller: the game may be about to start one. */
void port_dmac_wake(void);
/* Waits until a channel's STR is clear. */
void port_dmac_wait(int channel);
/* (the kernel) The game's thread sleeps until a vblank is due (1), or runs again (0): the controller naps
   while it sleeps, as nothing can start a channel then. */
void port_dmac_game_sleeps(int sleeps);
/* (the kernel) The channels among `wanted` started since the last call, once their transfers are done:
   their end interrupts are due. */
uint32_t port_dmac_ends(uint32_t wanted);
/* (port_gs_post_vsync) Queues a vblank's scanout after the transfers started before it. */
void port_dmac_post_vsync(void);
/* (the controller) PATH3 may go on: it was unmasked, or a PATH1 or PATH2 packet ended. */
void port_gif_path3_poll(void);
/* The channel's CHCR as the game sees it, and transfers finished so far. */
volatile int *port_dmac_chcr(int channel);
uint64_t port_dmac_transfers(int channel);
/* Runs fn(arg) on the controller's thread, which owns the GS, and returns when it has. */
void port_dmac_call(void (*fn)(void *), void *arg);

/* ---- The IPU's input (port/platform/ipu.c) --------------------------------------------------
   DMA channel 4, which the controller's thread leaves alone: it moves on the game's thread, as the
   movie decoder (port/sdk/libmpeg.c) takes the stream. */
/* Sees what the game wrote into D4_CHCR: a start, or a stop (the kernel calls it at EIntr, which
   ends the movie player's writes). */
void port_ipu_dma_sync(void);
/* The next quadword channel 4 sends; 0 while it is stopped or its chain has ended. */
int port_ipu_read_qword(uint8_t qword[16]);
/* Sets IPU_BP for a decoder that holds `unused_bits` bits it has read and not used. */
void port_ipu_set_bp(int unused_bits);
/* 1 while a movie plays (port/sdk/libmpeg.c: a decoder exists), from any thread */
int port_movie_playing(void);

/* ---- VIF1 and VU1 (port/platform/vif1.c, port/platform/vu1.c) -------------------------------
   Run on the controller's thread as DMA channel 1 feeds them. */
void port_vif1_reset(void);
/* Takes VIF codes and their data, in 32-bit words (any split: a command may span two calls). */
void port_vif1_feed(const uint32_t *words, size_t count);
/* VIF1's MSKPATH3: 1 while PATH3 is masked. */
int port_vif1_path3_masked(void);
/* XGKICK: sends the GIF packet at a VU1 data address (in qwords) by PATH1. */
void port_gif_path1_kick(uint32_t address);
/* The bytes of the GIF packet XGKICK would send from address, into out (32 KB); returns its size. */
size_t port_gif_path1_read(uint32_t address, uint8_t *out);

void port_vu1_reset(void);
/* MPG wrote micro memory: decode it again. */
void port_vu1_micro_written(void);
uint8_t *port_vu1_micro(void);
uint8_t *port_vu1_data(void);
/* Runs a microprogram from an address (in instructions) to its end, with VIF1's TOP and ITOP. */
void port_vu1_start(uint32_t address, uint32_t top, uint32_t itop);
/* MSCNT: runs on from where the last one ended. */
void port_vu1_continue(uint32_t top, uint32_t itop);
/* The address (in instructions) the running or last run started at: which program XGKICKs */
extern uint32_t port_vu1_run_pc;
/* --frame-rate 60: the running or last run's batch, a hash of what was unpacked for it (vif1.c), and
   the runs' count */
extern uint64_t port_vif1_run_key;
extern uint32_t port_vif1_run_serial;
/* --vu1 */
enum { PORT_VU1_INTERP, PORT_VU1_HLE, PORT_VU1_CHECK };
/* --vu1 check: the runs compared, and those where the HLE and the interpreter differed (each
   difference is told on stderr, the first few) */
extern uint64_t port_vu1_check_runs, port_vu1_check_differ;

/* ---- The GS (port/platform/gs.c, port/gs/gs_parallel.cpp) -----------------------------------
   Everything but port_gs_init and port_gs_post_vsync runs on the controller's thread. */
/* port_options.renderer: what draws. PORT_RENDERER_GS (paraLLEl-GS, --renderer gs) is for comparing against only */
#define PORT_RENDERER_GS 0
#define PORT_RENDERER_PC 1 /* (the PC renderer, --renderer pc: developers' only) */
#define PORT_RENDERER_SCENE 2 /* (the scene renderer, the default; the PC renderer's shell) */
/* port_options.draw_distance: --draw-distance 1, 1.5, 2, 4 or max */
enum { PORT_DRAW_DISTANCE_1 = 0, PORT_DRAW_DISTANCE_1_5, PORT_DRAW_DISTANCE_2, PORT_DRAW_DISTANCE_4, PORT_DRAW_DISTANCE_MAX,
       PORT_DRAW_DISTANCE_COUNT };
/* the level a name ("1", "1.5", "2", "4", "max") stands for, -1 for none; and a level's name */
int port_draw_distance_parse(const char *name);
/* 1 in a player build (KF4_PLAYER_BUILD): the draw distance is 1x, the PS2's, whatever settings.json says (the
   longer ones are not ready), and the player menu's others are dimmed; --draw-distance still chooses. 0 in the
   developers' builds */
static inline int port_draw_distance_locked(void) {
#ifdef KF4_PLAYER_BUILD
    return 1;
#else
    return 0;
#endif
}
const char *port_draw_distance_name(int level);
enum { PORT_PRESENTER_SDL = 0, PORT_PRESENTER_VULKAN = 1 };
void port_gs_print_stats(void);
/* --frame-rate: a quick load or teleport ends any cut of the pictures between (any thread) */
void port_gs_interp_cut_reset(void);
/* The renderer's scale (port_options.native_scale: 1 to 4, or 0 for auto), from the next vblank */
void port_gs_set_native_scale(int scale);
/* The scale the renderer draws at: port_options.native_scale, or for auto (0) the multiple of 448 lines
   nearest the height the window shows the picture at (port_video_picture_height()), 1 to 4; at most 2
   on an integrated GPU, 1 on any other that is not a discrete one (lavapipe) and with no window
   (headless) */
int port_gs_native_scale(void);
/* The height in pixels the window shows the picture at (port_video_fit), 0 with no window: written
   at each present, read by the GS's thread */
int port_video_picture_height(void);
/* The renderer's scale across: native_scale, or with --native-widescreen (and widescreen on) the
   smallest whole number at least the shape's width over 4:3's times it (port_shape_scale_x) */
int port_gs_native_scale_x(void);
/* The picture's shape now (port_options.widescreen; Fill's follows the window): any thread. port/platform/gs.c. */
PortShape port_picture_shape(void);
/* The window's size in pixels, for Fill (main thread, at each present) */
void port_widescreen_window_seen(int width, int height);
/* The picture's anti-aliasing (port_options.antialias: PORT_AA_*), from the next picture */
void port_gs_set_antialias(int method);
/* The renderer's mipmap levels (port_options.native_lod), from the next draw */
void port_gs_set_native_lod(int mode);
/* The renderer's anisotropic filtering (port_options.native_aniso: 1 off, 2 to 16), from the next draw */
void port_gs_set_native_aniso(int taps);
/* The renderer's 2D at a larger scale (port_options.native_2d), from the next draw */
void port_gs_set_native_2d(int mode);
/* The game's font (port_options.font), from the next vblank */
void port_gs_set_font(int font);
/* The controller's buttons the menus show (port_options.glyphs, GSN_GLYPHS_*), from the next vblank */
void port_gs_set_glyphs(int glyphs);
/* The keys bound to the face buttons changed: the keyboard's buttons drawn again with them (main thread) */
void port_gs_glyph_keys_changed(void);
/* The device the player uses changed (port_controls_device): with PORT_GLYPHS_AUTO, its buttons drawn (main thread) */
void port_gs_glyph_device_changed(void);
/* port_options.glyphs: the buttons of the device the player uses (not a GSN_GLYPHS_*, never sent to a renderer) */
#define PORT_GLYPHS_AUTO 4
/* --glyphs' and settings.json's names: GSN_GLYPHS_* for a name (-1 for none), a name for GSN_GLYPHS_* */
int port_glyphs_from_name(const char *name);
const char *port_glyphs_name(int glyphs);
/* The renderer's Z (port_options.native_layer_z), from the next draw */
void port_gs_set_native_layer_z(int mode);
/* --native-draw (port_options.native_draw), from the next frame */
void port_gs_set_native_draw(int kinds);
/* The --native-draw kinds (PORT_ND_*) the renderer draws: the PC renderer's, 0 under paraLLEl-GS */
int port_gs_native_kinds(void);
/* Whether the game's draws of --native-draw's kinds go to the renderer now (port_native_draw): always, but under the
   PC renderer only when it moves them in the pictures between itself (port_interp_on_gpu; docs/port/PC_RENDERER.md,
   step 5) or there are none (--frame-rate 30); the game's packets otherwise */
int port_gs_native_draws_now(void);

#define PORT_GS_FRAME_PIXELS (3840u * 2048u) /* the renderer at 4 times the PS2's 448 down, 6 across (--native-widescreen) */
typedef struct {
    uint32_t width, height;
    uint32_t *rgba; /* width * height pixels, R in the low byte */
} PortGsFrame;
/* The main thread, at start, before any other thread (it writes the process's environment): lets the Vulkan loader
   find the layers built with the game (port/gs/pc/pcr_sync2.h). Before port_gs_init. */
void port_gs_find_vulkan_layers(void);
/* Starts the renderer (after port_dmac_start), unless the run draws nothing. */
void port_gs_init(void);
/* 1 when there is a renderer. */
int port_gs_enabled(void);
/* 1 when the renderer draws alone: --frame-rate's pictures between ask it for the frame's uploads
   again instead of sending them (port/platform/frame_interp.c) */
int port_gs_replay_uploads(void);
/* --frame-rate's pictures between drawn on the GPU (port/platform/frame_interp.c, "On the GPU"): 1 when
   the PC renderer draws them (not KF4_PC_BETWEEN=0); the frame (a GsnInterpFrame, handed over: the
   renderer frees it) and each picture (a GsnInterpPicture) of gsn.h */
int port_gs_interp_gpu(void);
/* 1 when the renderer's pictures between leave the GS's memory as the game's frame left it (the scene renderer's: drawn
   into images of their own, docs/plans/scene-slice4-results.md), so that no exact restore is drawn after them */
int port_gs_between_leaves_memory(void);
/* 1: the renderer leaves out the pictures between it would not have ready by their time (the scene renderer's slice 5,
   port/gs/pc/pcr_budget.h): every picture between is asked for, cut by nothing */
int port_gs_budgets_pictures(void);
void port_gs_interp_frame(void *frame);
void port_gs_interp_picture(const void *picture);
/* A GIF packet by PATH1, 2 or 3, in whole qwords. */
void port_gs_gif(int path, const void *data, size_t bytes);
/* 1 when a path is between GIF packets (the GIF may hand the GS to another path). */
int port_gs_path_idle(int path);
/* Reads qwords of a local-to-host transfer (BITBLTBUF/TRXDIR 1) from the GS. */
void port_gs_read_fifo(void *dst, uint32_t qwords);
/* At vblank start (the game thread): queues the display registers for a scanout. */
void port_gs_post_vsync(void);
/* Waits until every queued vblank is scanned out (before the program stops). */
void port_gs_finish(void);
/* --stats printed now, once (main_host.c): before a run's own exit, while the Vulkan device is whole */
void port_print_stats(void);
/* The controller's side: a vblank is queued; scan it out. */
int port_gs_vsync_pending(void);
/* The renderer's pipelines made ahead at the start (docs/port/RENDERER.md, "Pipelines made ahead"): 1 while they
   are made (running), and while those not in the pipeline cache are (building: how many of how many); any thread */
int port_gs_shaders_running(void);
int port_gs_shaders_building(int *done, int *total);
void port_gs_run_vsync(void);

/* --frame-rate (port/platform/frame_interp.c), on the controller's thread: each GIF packet sent to the
   GS is kept (port_interp_keep) until the vblank; port_interp_vsync, before the vblank's scanout, keeps
   them on as the pending frame when they drew the game's world into the buffer not shown (for this
   vblank and the next); port_interp_reset starts the next vblank's (whole: every path is between
   packets).
   port_interp_forget drops what was kept and the last frame's camera (a state was loaded). */
void port_interp_keep(int path, const void *data, size_t bytes);
void port_interp_vsync(const uint64_t *privileged);
/* A picture between at this point of the vblank (phase 0 to 1): the frame kept drawn again into the
   buffer shown, everything moved to where it is at that time (1 when it was drawn; 0: the buffer shown
   is right as it is, or nothing to draw). port_interp_end_vblank after the vblank's last. */
int port_interp_picture(uint64_t vblank, double phase, void (*send)(int path, const void *data, size_t bytes));
void port_interp_end_vblank(void (*send)(int path, const void *data, size_t bytes));
/* 1 while a frame kept is being drawn between (the vblank's pictures come from it) */
int port_interp_active(void);
/* 1 when the pictures between are drawn on the GPU ("On the GPU": port_gs_interp_gpu, not KF4_INTERP_STILL's check nor
   KF4_INTERP_CPU) */
int port_interp_on_gpu(void);
/* The pictures a second (port_options.frame_rate, the screen's for PORT_FRAME_RATE_MONITOR), and the
   times in vblank (0 to 1) of the pictures shown in it: up to max, their count returned (the
   vblank's own, at 0, among them when it is shown; none for a vblank --game-speed leaves without one) */
int port_frame_rate_hz(void);
int port_interp_schedule(uint64_t vblank, double *phases, int max);
/* 1 if the vblank has a picture shown: always at 1x; above it, at 60 and below, the vblanks shown at 1x's rate of
   the host (its own picture, and the window's present) */
int port_interp_vblank_due(uint64_t vblank);
/* (port/platform/gs.c) The pictures between a vblank the renderer leaves out now because it fell behind
   (0: none; the F3 counter's "CUT") */
int port_interp_cut(void);
int port_interp_behind_lately(void);
void port_interp_reset(int whole);
void port_interp_forget(void);
void port_interp_print_stats(void);

/* Whole frames of the screens drawn as fields (port_whole_frame(); port/platform/field_frames.c), on
   the controller's thread: each GIF packet sent to the GS is kept (port_field_frames_keep) until the
   vblank; port_field_frames_vsync, before the vblank's scanout, when the display is in field mode and
   they drew one picture into the buffer not shown, sends them again through send into the buffer
   shown, half a line the other way, and gives 1 and the buffer they drew (*drawn), to be scanned out
   as the other field first; port_field_frames_reset starts the next vblank's (whole: every path is
   between packets; 0 also drops what was kept). */
void port_field_frames_keep(int path, const void *data, size_t bytes);
int port_field_frames_vsync(const uint64_t *privileged, void (*send)(int path, const void *data, size_t bytes),
                            uint32_t *drawn);
void port_field_frames_reset(int whole);
uint64_t port_field_frames_replays(void);

/* ---- The window (port/platform/video.c) -------------------------------------------------- */
/* Before port_gs_init: the window the Vulkan presenter shows (when it is wanted), so that the PC renderer chooses a
   GPU and a queue that can present to it (port_video_make_surface) */
void port_video_open_window(void);
void port_video_init(void);
/* A Vulkan surface (VkSurfaceKHR) for the window opened by port_video_open_window, on the instance (VkInstance):
   1, or 0 without the window. The caller destroys it. On the DMA controller's thread (the PC renderer's opening). */
int port_video_make_surface(void *instance, uint64_t *surface);
/* A picture's tag: the vblank it belongs to, and when in it (phase, 0 to 1: 0 is the vblank's own
   picture; --frame-rate above 60 has more between two vblanks). The window shows each at its time. */
#define PORT_PICTURE_TAG(vblank, phase) (((uint64_t)(vblank) << 16) | (uint64_t)((phase) * 65536.0) & 0xFFFF)
#define PORT_PICTURE_VBLANK(tag) ((tag) >> 16)
#define PORT_PICTURE_PHASE(tag) ((double)((tag) & 0xFFFF) / 65536.0)
/* (the controller's or the GS's thread) a picture for the window, with its tag */
void port_video_submit(const PortGsFrame *frame, uint64_t tag);
/* (the controller's or the GS's thread) a picture that is the renderer's image on the GPU
   (pcr_scanout_take_tag) */
void port_video_submit_image(uint64_t tag);
/* (the game thread) the wall time (port_wall_seconds) a vblank is shown at: its pictures' times */
void port_video_vblank(uint64_t vblank, double wall);
/* (the game thread) until the wall time `until` (or a little before it), shows the pictures between
   vblanks (frame rates above 60) as their times come; the caller sleeps the rest. port_video_poll, from
   the kernel's calls between vblanks: shows one that is due. */
void port_video_wait(double until);
void port_video_poll(void);
/* How the picture is scaled to the window: PORT_SCALING_ (the settings', or --present-scaling), and the
   sharpening's strength (0 to 1) */
enum { PORT_SCALING_SHARP = 0, PORT_SCALING_SMOOTH = 1, PORT_SCALING_BEST = 2 };
int port_video_scaling(void);
/* (port/platform/gs.c) the size the window shows the picture at, which the renderer scales it to with
   the best scaling (0 x 0: none) */
void port_gs_present_scale(int width, int height, float sharpen);
float port_video_sharpen(void);
/* The screen shader the picture is drawn with: PORT_SCREEN_, port/include/port/screen_shader.h (the settings', or
   --screen-shader) */
int port_video_screen_shader(void);
/* the refresh rate of the window's screen (Hz), 0 when not known (no window) */
int port_video_refresh_rate(void);
/* (the game's thread) the game's SDL_Window, NULL with none (headless, or before port_video_init) */
void *port_video_window(void);
/* (any thread) the window's screen refreshed at seen_s (port_wall_seconds): its vblank as the system knows it
   (port/include/port/screen_vblank.h), or the KF4_PRESENT_SIM screen's. The screen's refresh clock learns from
   them (port/include/port/refresh_clock.h). */
void port_video_refresh_seen(double seen_s);
/* (the controller's thread) --frame-rate monitor: the times in the vblank (0 to 1) of its pictures, one a
   refresh of the screen, each the world a little before the refresh it is shown at, by as much as the
   renderer's pictures need (port/platform/video.c, "Pictures timed by the screen's refreshes";
   port_interp_schedule). Up to max, their count returned; -1 while the refresh clock is not sure of the
   screen's refreshes. */
int port_video_refresh_schedule(uint64_t vblank, double *phases, int max);
/* Any thread: a wall time (port_wall_seconds) in the game's vblanks (the newest vblank's number and how far past its
   time), as a picture's tag reckons it; -1 while the vblanks' times are not known */
double port_video_vblanks_at(double wall_s);
/* Any thread: the wall time (port_wall_seconds) the window shows a picture handed over in time, by its tag; 0 while
   the vblanks' times are not known */
double port_video_picture_due_s(uint64_t tag);
/* 1 in a --headless run with KF4_PRESENT_SIM (a test of the window's pacing, with nothing drawn) */
int port_video_simulated(void);
/* 1 while the window is the Vulkan presenter's, which takes the renderer's picture as an image */
int port_video_takes_images(void);
/* the presenter running: PORT_PRESENTER_ (SDL when the Vulkan one was asked for and did not start) */
int port_video_presenter(void);
/* (the controller's thread) writes the picture as <dump-dir>/frame_<vblank>.png */
void port_video_dump(const PortGsFrame *frame, uint64_t vblank);
/* the same, under its own name in --dump-dir */
void port_video_dump_named(const PortGsFrame *frame, const char *name);
/* writes RGBA pixels (R in the low byte) as an RGB PNG: 1 when it was written */
int port_png_write(const char *path, const uint32_t *rgba, uint32_t width, uint32_t height);
/* (the game thread, at vblank) shows the newest picture due and keeps the window alive */
void port_video_present(void);
void port_video_show_blank(void);
/* --stats: how the pictures reached the window */
void port_video_print_stats(void);
/* The new pictures presented to the window a second (by the game's thread or the pictures' own),
   sampled twice a second; 0 with no window */
double port_video_pictures_per_second(void);
/* The frame-rate counter (port_options.show_fps), drawn by the presenters over the picture at x, y,
   width x height in the window's pixels, as squares (fill: rgba with R in the low byte, alpha in the high);
   port_video_counter_height: how far down from the picture's top margin it reaches (0: not shown) */
int port_video_counter_shown(void);
int port_video_counter_height(int height);
void port_video_counter_draw(void (*fill)(void *context, int x, int y, int width, int height, unsigned int rgba),
                             void *context, int x, int y, int width, int height);

/* ---- The disc (port/platform/disc.c) --------------------------------------------------------
   The user's own disc, as an ISO 9660 image or as the folder it was extracted to, read by sector
   number as the drive reads it. */
#define DISC_SECTOR_SIZE 2048u
/* Opens the disc and chooses the data archive to play from (port/include/port/disc_release.h): the one in
   `language` ("fr"; NULL or "" for the default), else English, else the disc's first. Stops the program when the
   path is not King's Field IV's disc. */
void port_disc_open(const char *path, const char *language);
/* What port_disc_open found, for the log, the settings and the problem report */
typedef struct {
    const char *boot;       /* SYSTEM.CNF's BOOT2 file: "SLES_509.20" ("" when it names none) */
    const char *serial;     /* the release's product code: "SLES-50920" ("" for one Holyland does not know) */
    const char *region;     /* "European" ("" likewise) */
    unsigned languages;     /* the languages its archives hold: bit (1 << DiscLanguage) each */
    int language;           /* the DiscLanguage played */
} PortDiscInfo;
const PortDiscInfo *port_disc_info(void);
/* The disc and language played, as the redrawn pictures' tables name them (port/gs/shared/button_pictures_data.h and the like, made by
   tools/make_*_pictures.py): the serial and the language's code, "SLES-50920 de" ("SLUS-20318 en" for the USA disc) */
const char *port_disc_played(void);
/* Finds a file by its ISO 9660 path ("\DATA\KF4.DAT;1", any case, the version optional):
   1 and its first sector and size, or 0. The game's own paths read the chosen archive's files: "\DATA\KF4.DAT"
   is the archive ("\DATA\KF4_FRA.DAT"), its movies the language's ("\DATA\KF4OP_F.PSS"). */
int port_disc_find(const char *path, uint32_t *lsn, uint32_t *size);
/* Finds a member of KF4.DAT by its name ("097.map", any case): 1 and its first sector and size, or 0. */
int port_disc_find_member(const char *name, uint32_t *lsn, uint32_t *size);
/* Reads sectors into buffer; 0 when they are past the end of the disc. */
int port_disc_read(uint32_t lsn, uint32_t sectors, void *buffer);
/* The name of the file a sector belongs to, for the log (NULL: none). */
const char *port_disc_name_at(uint32_t lsn, uint32_t *first_lsn);
/* Replaces a member of KF4.DAT ("font.txc", "param/item_nam.prm") with new contents, kept in memory and read
   at sectors past the disc's end; KF4.DAT's table, read by the game, is changed to point there. The data is
   copied. 1, or 0 when there is no such member. A second call for the same member replaces the first. */
int port_disc_replace_member(const char *name, const void *data, uint32_t size);

/* ---- The log --------------------------------------------------------------------------------
   port_log writes one line to the state log (--log), port_event the same with the vblank count,
   for the things that happen between frames (files opened, movies, the saves). */
void port_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void port_event(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
int port_log_enabled(void);

/* The game's state in one line (game/state_log.c), written to the log once a frame. */
void kf4_game_state(char *line, size_t size);

/* ---- The pad (port/sdk/libpad.c) ------------------------------------------------------------ */
void port_pad_init(void);
/* Once a vblank: SDL's events. */
void port_pad_poll(void);

/* ---- Small host helpers (port/platform/host_time.c) --------------------------------------- */
/* Seconds since the program started, from the host's monotonic clock. */
double port_wall_seconds(void);
/* Sleeps for about the given seconds. */
void port_sleep(double seconds);
/* The host's fastest monotonic counter (for --stats), and its ticks a second. */
uint64_t port_ticks(void);
double port_ticks_per_second(void);

#endif /* PORT_PLATFORM_H */
