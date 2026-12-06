/* The PC program's entry: reads the command line, sets up the host side, then runs the game's own
   main.

     kf4 --disc <image.iso, image.chd or folder> [options]
       --disc PATH       the user's own disc: an ISO or CHD image, or the folder it was extracted to
                         (or KF4_DISC in the environment; KF4_DISC_CHOSEN, set by a restart
                         on another disc, beats both)
       --fast            do not hold the game to 59.94 vblanks a second
       --door-speed N    doors open and close this many times faster than on the PS2: 2 to 8, or 1
                         for the default speed
       --game-speed N    the whole game this many times faster than the host (1, the PS2's, by
                         default; 2: twice as fast, every vblank, timer, animation and control;
                         the music and sounds keep their own speed)
                         From 1 to 2; ignored with --fast (which holds the game to no clock)
                         Only while the game simulates: the menus, the pauses and the cinematics
                         run at the PS2's 1x whatever this says.
                         The player menu's Gameplay page changes it in play, 1x to 2x in quarters (F1)
       --frames N        stop after N vblanks
       --input FILE      press the buttons a pad script says (port/sdk/libpad.c) instead of SDL's
       --log FILE        write the game's state each vblank, and what happens between ("-": stderr)
       --clock DATE      the disc drive's clock, YYYY-MM-DDTHH:MM:SS (Japan's time), not the host's
       --headless        no SDL at all: no window, and the GS draws only for --dump-frames and
                         GS captures (--gs-capture-at, KF4_DEBUG_AT)
       --no-gs           draw nothing (VIF1 and VU1 still run)
       --renderer NAME   who draws: scene (the default: the scene renderer, port/gs/scene/), pc (the
                         PC renderer it replaces, port/gs/pc/) or gs (paraLLEl-GS, the accurate GS,
                         for comparing pictures against); the last two developers' only
       --presenter NAME  how the picture reaches the window: vulkan (the default: a swapchain on
                         the renderer's device, the picture kept on the GPU;
                         port/platform/present_vk.cpp) or sdl (SDL_Renderer); without the renderer,
                         or if vulkan cannot start, sdl
       --native-scale N  the renderer draws at N times the PS2's resolution (1 to 4), or auto (the
                         default): the multiple of 448 lines nearest the picture's height in the
                         window (1440: 3; 2160: 4), at most 2 on an integrated GPU, 1 with no window
       --native-widescreen, --no-native-widescreen
                         with --widescreen, the renderer draws the 16:9 picture wider still, with
                         square pixels: 4/3 of --native-scale across, rounded up (2, 3, 4, 6); on in
                         a new settings.json, off without one (headless)
       --interlaced-menus the menus, title and logos a field at a time, as a TV shows them, for a
                         CRT (port_whole_fields()); off by default
       --flicker-filter  the game's flicker filter, as on the PS2: each row of the picture blended
                         half with the row above (port_flicker_filter()); off by default
       --antialias MODE  the picture's anti-aliasing: off (the picture as drawn; the default without
                         a settings.json), fxaa (FXAA over the picture at the renderer's resolution,
                         before it is scaled to the window: edges smoothed, the 2D's too), smaa
                         (SMAA 1x there: edges found by their shape, fine detail softened less) or
                         smaa_t2x (SMAA T2x: the 3D drawn half a pixel apart in turn and two
                         pictures resolved, for the shimmer of thin edges in motion)
       --native-2d MODE  at a --native-scale above 1, the 2D's textures (the font, the HUD, the menus'
                         and title's pictures) that the game reads nearest: smooth (the default: read
                         bilinear where they are magnified, so letters have smooth, even edges) or ps2
                         (nearest, at the GS pixel's point: each texel a block, as the PS2 at 1x)
       --font MODE       the game's font: ps2 (the default: the disc's) or sharp (its English letters,
                         and the words the menu draws as pictures, drawn again from IPA
                         Mincho four times as fine, crisp at any resolution)
       --language CODE   which of the disc's languages to play, where it holds more than one (the
                         European disc: en, fr, de, it or es; docs/port/DISCS.md). The default is
                         the settings' Language, else the system's language if the disc has it,
                         else English
       --glyphs STYLE    the controller's buttons the menus show: auto (the default: those of what
                         was used last, the keyboard and mouse or a controller), original (the
                         disc's), playstation (drawn again sharper), xbox (the Xbox controller's
                         letters: A for cross, B circle, X square, Y triangle) or keyboard (the keys
                         they are bound to)
       --scene-depth MODE the scene renderer's depth, the player menu's Depth: high (the default: the GS's
                         whole Z at each pixel, the layers over a surface settled by the stencil;
                         also exact), low (the GPU's own, interpolated; also gpu) or unsettled
                         (developers': as high, the layers left with the depth they were tested with)
       --native-lod MODE the mipmap level the renderer reads textures at: scale (the default: the
                         GS's level made finer by log2 of --native-scale, the detail of the larger
                         picture; at 1x the PS2's), ps2 (the GS's level, picked for 640x448) or
                         full (level 0, the finest, at every distance)
       --native-aniso N  anisotropic filtering: up to N reads (1, off, the default: the PS2's
                         levels; 2, 4, 8 or 16) along a pixel's footprint on the texture, for floors
                         and walls at a grazing angle. On, the scene renderer reads the 3D's bilinear
                         textures at the GPU's own level, their smaller levels made on the PC
                         (port/gs/shared/mip_chain.h)
       --native-layer-z MODE
                         how the renderer keeps and tests the 3D's Z: tolerant (the default: Z's
                         fraction kept, straight seams where surfaces meet, and the layers the game
                         blends over its surfaces Z tested within one Z: no hatching, teeth or lace)
                         or ps2 (the GS's whole numbers)
       --native-draw off|on|KINDS
                         draw these kinds of the game's 3D at the game's level (docs/port/NATIVE_DRAW.md):
                         the patched draw code hands them to the renderer core, and the renderer draws
                         them with a vertex shader doing VU1's maths, instead of VU1 and its packets.
                         on: the kinds that have passed their checks (map, sky, items, objects, picked,
                         entities, arm, gold, effects, shadows, water and passes); KINDS, by name: map, models
                         (objects and picked), skinned (or entities), arm, sky, effects, shadows,
                         reflection, water, passes, items, objects, picked, gold. off is
                         the game as without it. The default is on, unless settings.json says "native_draw":
                         "off". A list of kinds is this run's
       --native-wave-uvs ps2|gpu|cpu|late
                         with --native-draw map, the wave UVs of the water records: ps2 (the default: the
                         PS2 path's picture, late, or gpu with the test wait), gpu (the frame's offsets
                         added in the shader), cpu (the coordinates the game wrote, the blocks parsed
                         again each frame; gpu's picture) or late (the offsets of the frame after, as the
                         PS2 path's DMA mostly reads them)
       --sky modern|ps2  with --native-draw sky, how the sky is drawn: modern (the default: the dome
                         centred on the eye and behind everything, so what lies beyond it shows) or ps2
                         (at the feet with its real distance, as the PS2 draws it). modern keeps the
                         PS2's where other records are drawn before the sky (maps 000 and 004)
       --reflection-clip on|off
                         with --native-draw, the water's reflection cut at the water: on (the default:
                         what is under the water, a zombie's feet in a pond, is not reflected) or off
                         (as the PS2 draws it: the whole scene mirrored, the feet showing above the
                         water). Not the PS2 path's draws (port_reflection_clip())
       --arachnophobia on|off
                         each spider drawn as a picture of a puppy, and silent: on, or
                         off (the default: as on the PS2; game/arachnophobia.h)
       --test-dma-wait   (tests) each frame's packet chain waited for as soon as it is sent: the PS2
                         path then draws the blocks the game changes as the game drew them
       --vu1 NAME        who runs the VU1 programs (0x000, 0x280, 0x5A0, 0x700; 0x276 passes
                         packets through): hle (the default: computed directly, the interpreter's
                         results to the bit; port/platform/vu1_hle*.c), interp (the cycle-accurate
                         interpreter) or check (both, compared run by run, differences on stderr
                         and counted by --stats)
       --no-deinterlace, --no-progressive, --no-anti-blur, --no-adapt-width, --no-whole-frame
                         turn off one of the ways the PC picture differs from the GS's raw output
       --no-seamless-scroll
                         the scrolling textures (the sky's clouds, the lava, the water) as on the PS2,
                         with a seam where they repeat (port_seamless_scroll())
       --ps2-scanout     turn them all off (and --flicker-filter on)
       --widescreen      the opt-in 16:9 picture: a wider view, the 2D kept at 4:3 (port/platform/gs.c)
       --widescreen=SHAPE
                         the same at another shape: off, 16:9, 16:10, 21:9, 32:9, or fill (the window's)
       --fov N           the 3D view's horizontal field in degrees at 4:3 (64, the game's own, by
                         default; 30 to 120). Widescreen widens it further; applies at once
       --widescreen-hud-centred
                         the same, with the HUD in the 4:3 middle instead of the 16:9 corner
       --present-scaling sharp|smooth|best
                         how the picture is fitted to the window: nearest, bilinear, or best (the
                         default: the renderer scales it with a cubic, area-weighted when made
                         smaller, on linear light; present_scale.frag)
       --present-sharpen X
                         contrast-adaptive sharpening after the scaling, 0 (off) to 1
       --screen-shader off|scanlines|crt|crt_curved|crt_hyllian
                         the picture drawn like a CRT shows it (the Vulkan presenter's,
                         port/platform/present_vk_screen.cpp), whatever settings.json says
       --dump-present WxH
                         --dump-frames writes the picture as a WxH window shows it with the best
                         scaling (and --present-sharpen)
       --frame-rate 30|60|120|144|240|N|monitor|unlocked
                         the opt-in higher frame rates: pictures between the game's 30 a second
                         in play, each drawn from the game's frame with the camera, the moving
                         models, the HUD, fades and scrolling textures moved to where they are at
                         that time (port/platform/frame_interp.c); monitor: the window's screen's
                         refresh rate; unlocked: as many as the renderer keeps up with (the
                         swapchain mailbox with VSync, immediate without); 30, the PS2's, by default
       --frame-rate-cap N
                         unlocked no faster than N pictures a second (a few under a VRR screen's
                         rate keeps it in its range); 0, no cap, by default
       --tearing         unlocked's pictures shown at once, tearing (the swapchain immediate:
                         the least latency), not the newest at each refresh (mailbox, by default)
       --adaptive-sync   for a VRR screen (FreeSync, G-Sync): each picture shown when it comes, the
                         screen waiting for it (the swapchain FIFO at every rate), and every rate
                         kept a little under the screen's (161 at 170 Hz); off by default
       --draw-distance N the opt-in longer view: the fog and the far plane N times as far (1, the
                         PS2's, by default; 1.5, 2, 4, or max: no distance fog) (game/draw_distance.c)
       --draw-distance-sky ps2|push
                         with --draw-distance, the sky keeps the PS2's fog (the default) or has its
                         fog pushed out as well
       --myus-necklace   the opt-in mod: the effect of Myu's Necklace always, worn or not
       --no-hit-jolt     the opt-in mod: a hard hit from an enemy does not throw the view down
       --auto-loot-gold  the opt-in mod: the gold an enemy drops when you kill it is automatically looted
       --extended-stats  the opt-in mod: the extended stats panel and hit log (F6; docs/port/EXTENDED_STATS.md)
       --automap         the opt-in mod: the automap, a map of where you have been (M; docs/port/AUTOMAP.md)
       --automap-cheats  the automap with all its cheats on (the whole map, items, enemies, secrets, hints)
       --hands           the opt-in mod: two weapons, two spells and five hotkeys, swapped on keys, with a cross
                         of cards at the bottom left (port/include/port/hands.h); --weapon-sets is the old name
       --show-fps        the frame-rate counter in the picture's top right corner (F3 shows and hides it)
       --invincible      debugging: the player loses no HP and does not die (the player menu's Cheats tab)
       --cinematic-camera  the trailer's cheat on: V or the pad's mute key flies the camera
                         (port/include/port/cinematic.h); a pad script's "event cinematic_camera" presses it
       --enemies-ignore  the trailer's cheat on: enemies never notice the player
       --cheats LIST     debugging: once in play, spells, equipment, items and/or magic (comma-separated,
                         or all), as the player menu's Cheats tab does; spells1, spells2 or spells3 for the
                         spells at that level (3 otherwise) (port/include/port/cheats.h)
       --dump-frames N,N write the picture shown at these vblanks as PNGs
       --dump-dir DIR    where --dump-frames writes (the current directory by default)
       --host-dir DIR    where host0: files go (the current directory by default)
       --stats           at exit, print the time the DMA controller's thread spent in VU1, in
                         handing GIF packets to the GS and in vsyncs, and VU1's runs and instructions
       --audio-dump FILE write the sound as a 48 kHz WAV file
       --no-audio        play no sound (it is still made, for --audio-dump)
       --saves DIR       the folder the game's saves go in (by default saves in the data folder, next
                         to settings.json); "none": saving is off
       --import-card F   copy King's Field IV's saves from a PS2 memory card (PCSX2's or RetroArch's
                         Mcd001.ps2, or a PCSX2 folder card) into empty saves of the save folder,
                         and exit; a save is never replaced (no --disc needed). The first-start
                         setup's Emulator Saves page does the same.
       --mods DIR        the folder of mods: replacement game files and text, one folder each (by default
                         mods in the data folder; port/include/port/mods.h); "none": no mods. A run with
                         --headless or --input has none unless --mods names a folder (or KF4_READ_SETTINGS=1)
       --record-input F  write what the pad and keyboard send as a pad script, to replay with --input
                         with the turns mouse look, the run key and twin-stick give the game (the
                         sound follows the game's clock); replay from the same start: --clock,
                         --quick-load and the data folder (KF4_DATA_DIR, KF4_READ_SETTINGS=1);
                         tools/record_input.py records and replays so (tools/README.md)
       --state-save-at VBLANK[:SLOT|:FILE],...
                         save a state at these vblanks (port/platform/savestate.c)
       --state-load [VBLANK:]SLOT|FILE
                         load a state before the game starts, or at that vblank
       --quick-save-at VBLANK[:SLOT|:FILE],...
                         take a quick save once in play from these vblanks (port/platform/quicksave.c)
       --quick-load [VBLANK:]SLOT|FILE,...
                         load a quick save on the title screen, or in play once the run reaches VBLANK;
                         several, in vblank order, are loaded one after another
       --teleport [VBLANK:]MAP[:PLACE]
                         once in play (from VBLANK), put the player in that map at its PLACE-th place
                         (0, the map's start, when left out; VBLANK:MAP:PLACE with a vblank), keeping
                         the game's progress, as the menu's Cheats > Teleport does (port/platform/teleport.c)
       --gs-capture-at VBLANK[:N],...
                         write a GS frame capture of N vblanks (2 when left out) from these vblanks,
                         for kf4-gsreplay (port/debug/gs_capture.c; F9 does the same)
       --profile-at VBLANK:SECONDS:FILE
                         record a profile run (docs/port/PROFILING.md): every thread's functions by CPU
                         time (Linux) and the GPU's time by kind of work, from VBLANK for SECONDS of the
                         game's vblanks, written to FILE for tools/sampler/stacks.py; KF4_GPU_DETAIL=1
                         also times the PC renderer's draws by shader state
       --flash-recorder off|on|SECONDS[,HEIGHT]
                         the flash recorder (F8, docs/port/README.md "Debugging"): the last SECONDS of
                         presented pictures (2 for on, the default) kept on the GPU at HEIGHT rows (540),
                         written out as PNGs by the key; Vulkan presenter only. Held to 512 MB: at a
                         high frame rate the pictures are kept smaller (270 rows at least), then fewer
       --fpu-round zero|nearest
                         how the game's float maths rounds: as the EE's FPU (zero, the default:
                         toward zero, no denormals) or as the PC's IEEE floats (nearest), to compare
                         (port/include/port/platform.h)
   With a window and no pad script, settings.json (port/overlay/settings.c, the overlay's F1) fills in
   what the command line does not say. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/antialias.h"
#include "port/screen_shader.h"
#include "port/automap.h"
#include "port/cinematic.h"
#include "port/data_dir.h"
#include "port/hands.h"
#include "port/audio.h"
#include "port/debug.h"
#include "port/host.h"
#include "port/host_load.h"
#include "port/disc_fixes.h"
#include "port/disc_release.h"
#include "port/platform.h"
#include "port/play_priority.h"
#include "port/thread_name.h"
#include "port/version.h"
#include "port/mods.h"
#include "port/mod_api.h"
#include "port/frame_profiler.h"
#include "port/profile_run.h"
#include "port/settings.h"
#include "port/savestate.h"
#include "port/scene_depth.h"
#include "port/quicksave.h"
#include "port/save_files.h"
#include "port/card_import.h"
#include "port/teleport.h"
#include "port/cheats.h"
#include "port/crash_note.h"
#include "port/stats.h"

static int parse_cheats(const char *list);
#include "port/sanitize.h"

#ifdef _WIN32
#include <windows.h>
/* A crash on Windows says where it was, which `llvm-addr2line -f -e kf4.exe ADDRESS` names (the
   program is linked at a fixed address) */
/* "module+offset" for an address (a crash in a driver or a Vulkan layer is not in kf4.exe) */
static void crash_where(const void *address, char *out, size_t size) {
    HMODULE module = NULL;
    char path[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)address, &module) && module) {
        GetModuleFileNameA(module, path, sizeof path);
    }
    const char *name = strrchr(path, '\\');
    snprintf(out, size, "%s+0x%llx", name ? name + 1 : path,
             (unsigned long long)((const char *)address - (const char *)module));
}

static LONG WINAPI crash_report(EXCEPTION_POINTERS *e) {
    char where[MAX_PATH + 32];
    crash_where(e->ExceptionRecord->ExceptionAddress, where, sizeof where);
    fprintf(stderr, "[port] crashed: exception 0x%08lx at %p (%s)\n", (unsigned long)e->ExceptionRecord->ExceptionCode,
            e->ExceptionRecord->ExceptionAddress, where);
    fprintf(stderr, "[port] on thread %lu%s%s\n", (unsigned long)GetCurrentThreadId(),
            port_crash_note()[0] ? ", which was " : " (no note of what it was doing)", port_crash_note());
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && e->ExceptionRecord->NumberParameters >= 2) {
        fprintf(stderr, "[port] (a %s of %p)\n", e->ExceptionRecord->ExceptionInformation[0] ? "write" : "read",
                (void *)e->ExceptionRecord->ExceptionInformation[1]);
    }
#if defined(_M_X64) || defined(__x86_64__)
    /* the callers, unwound from each module's .pdata (no symbols here: llvm-addr2line names kf4.exe's) */
    CONTEXT context = *e->ContextRecord;
    for (int depth = 0; depth < 32 && context.Rip; depth++) {
        DWORD64 base = 0;
        PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(context.Rip, &base, NULL);
        if (!function) {
            context.Rip = *(DWORD64 *)context.Rsp; /* a leaf: the return address is on the stack */
            context.Rsp += 8;
        } else {
            void *handler_data = NULL;
            DWORD64 frame = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, context.Rip, function, &context, &handler_data, &frame, NULL);
        }
        if (!context.Rip) {
            break;
        }
        crash_where((const void *)context.Rip, where, sizeof where);
        fprintf(stderr, "[port]   called from %p (%s)\n", (void *)context.Rip, where);
    }
#endif
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

#if PORT_ASAN
/* ASan's defaults for this program (ASAN_OPTIONS overrides them): no fake stacks, which would keep
   locals outside the EE threads' stacks, where a save state does not see them; no leak check at exit */
const char *__asan_default_options(void) {
    return "detect_stack_use_after_return=0:detect_leaks=0";
}
#endif

PortOptions port_options;
PortStats port_stats;

static FILE *log_file;

static void usage(const char *program) {
    fprintf(stderr,
            "usage: %s --disc <image.iso|image.chd|folder> [--fast] [--door-speed N] [--game-speed N] [--frames N] [--input FILE] [--log FILE|-]\n"
            "          [--clock YYYY-MM-DDTHH:MM:SS] [--headless] [--no-gs] [--ps2-scanout] [--host-dir DIR]\n"
            "          [--dump-frames N,N,...] [--dump-dir DIR] [--stats]\n"
            "          [--audio-dump FILE] [--no-audio] [--saves DIR|none] [--import-card FILE] [--mods DIR|none]\n"
            "          [--record-input FILE] [--state-save-at VBLANK[:SLOT|:FILE],...]\n"
            "          [--state-load [VBLANK:]SLOT|FILE] [--quick-save-at VBLANK[:SLOT|:FILE],...]\n"
            "          [--quick-load [VBLANK:]SLOT|FILE,...] [--widescreen[=SHAPE]] [--widescreen-hud-centred] [--fov N]\n"
            "          [--gs-capture-at VBLANK[:N],...] [--profile-at VBLANK:SECONDS:FILE] [--flash-recorder off|on|SECONDS[,HEIGHT]] [--myus-necklace] [--no-hit-jolt] [--auto-loot-gold] [--extended-stats] [--automap] [--automap-cheats] [--hands] [--show-fps] [--invincible] [--cinematic-camera] [--enemies-ignore] [--cheats LIST] [--fpu-round zero|nearest]\n"
            "          [--teleport [VBLANK:]MAP[:PLACE]] [--renderer scene|pc|gs]\n"
            "          [--presenter vulkan|sdl] [--native-scale auto|1-4] [--native-widescreen] [--no-native-widescreen]\n"
            "          [--antialias off|fxaa|smaa|smaa_t2x] [--flicker-filter]\n"
            "          [--screen-shader off|scanlines|crt|crt_curved|crt_hyllian]\n"
            "          [--native-lod scale|ps2|full] [--native-aniso 1|2|4|8|16]\n"
            "          [--native-2d smooth|ps2] [--font sharp|ps2]\n"
            "          [--language en|fr|de|it|es|ja]\n"
            "          [--glyphs auto|original|playstation|xbox|keyboard] [--scene-depth high|low|unsettled]\n"
            "          [--native-layer-z tolerant|ps2]\n"
            "          [--native-wave-uvs ps2|gpu|cpu|late] [--sky modern|ps2] [--reflection-clip on|off]\n"
            "          [--arachnophobia on|off]\n"
            "          [--test-dma-wait]\n"
            "          [--vu1 hle|interp|check] [--frame-rate 30|60|120|144|240|monitor|unlocked]\n"
            "          [--draw-distance 1|1.5|2|4|max] [--draw-distance-sky ps2|push]\n",
            program);
    exit(2);
}

static void parse_clock(const char *text) {
    int *f = port_options.clock_fields;

    if (sscanf(text, "%d-%d-%dT%d:%d:%d", &f[0], &f[1], &f[2], &f[3], &f[4], &f[5]) != 6 || f[0] < 2000 ||
        f[0] > 2099 || f[1] < 1 || f[1] > 12 || f[2] < 1 || f[2] > 31 || f[3] > 23 || f[4] > 59 || f[5] > 59) {
        fprintf(stderr, "--clock wants YYYY-MM-DDTHH:MM:SS (2000 to 2099), not %s\n", text);
        exit(2);
    }
    port_options.clock_fixed = 1;
}

static const char *gs_capture_at; /* --gs-capture-at (port/debug/gs_capture.c) */
static const char *import_card;   /* --import-card: a memory card image whose saves are copied in (port/platform/card_import.c) */

/* --flash-recorder off|on|SECONDS[,HEIGHT] */
static int parse_flash_recorder(const char *value) {
    char *end;
    double seconds;

    if (strcmp(value, "off") == 0) {
        port_options.flash_seconds = 0;
        return 1;
    }
    if (strcmp(value, "on") == 0) {
        port_options.flash_seconds = 2;
        return 1;
    }
    seconds = strtod(value, &end);
    if (end == value || !(seconds >= 0 && seconds <= 30)) {
        return 0;
    }
    port_options.flash_seconds = (float)seconds;
    if (*end == ',') {
        long height = strtol(end + 1, &end, 10);

        if (height < 90 || height > 2160) {
            return 0;
        }
        port_options.flash_height = (int)height;
    }
    return *end == 0;
}

int port_native_draw_parse(const char *value); /* (below) */

static void parse_options(int argc, char **argv) {
    int i;

    port_options.disc = getenv("KF4_DISC");
    port_options.door_speed = 1;
    port_options.equipped_mark = 0; /* (settings.json's, off by default; no command-line switch) */
    port_options.item_categories = 0; /* (the same) */
    port_options.detailed_notices = 0; /* (the same) */
    port_options.instant_smith = 0;
    port_options.smith_jobs = 0;
    port_options.attack_tracking = 100; /* (the PS2's) */
    port_options.sidestep_room = 100; /* (the PS2's) */
    port_options.fov = 64;
    port_options.game_speed = 1.0f;
    port_options.deinterlace = port_options.progressive = port_options.anti_blur = port_options.adapt_width = 1;
    port_options.whole_frame = 1;
    port_options.seamless_scroll = 1;
    port_options.native_scale = 0; /* auto: port_gs_native_scale() */
    port_options.frame_rate = 30;
    port_options.flash_seconds = 2; /* the flash recorder (F8): on */
    port_options.flash_height = 540;
    port_options.present_scaling = -1;
    port_options.screen_shader = -1;
    port_options.present_sharpen = -1;
    port_options.antialias = PORT_AA_OFF;
    port_options.native_lod = 1; /* GSN_LOD_SCALE */
    port_options.native_aniso = 1;
    if (getenv("KF4_SCN_NORMALS_SHADING")) {
        port_options.normal_maps_shading = atoi(getenv("KF4_SCN_NORMALS_SHADING")) != 0;
    }
    if (getenv("KF4_SCN_NORMALS")) {
        double asked = atof(getenv("KF4_SCN_NORMALS"));
        port_options.normal_maps = asked > 0 && asked <= 4 ? (int)(asked * 100 + 0.5) : 0;
    }
    port_options.native_2d = 1;        /* GSN_2D_SMOOTH */
    port_options.font = 0;             /* GSN_FONT_PS2: the disc's */
    port_options.glyphs = PORT_GLYPHS_AUTO; /* what the player used last */
    port_options.native_layer_z = 1; /* GSN_LAYER_Z_TOLERANT */
    port_options.native_wave_uvs = PORT_WAVE_UVS_PS2;
    port_options.native_sky = PORT_SKY_MODERN;
    port_options.reflection_clip = 1;
    port_options.renderer = PORT_RENDERER_SCENE;
    port_options.presenter = PORT_PRESENTER_VULKAN;
    port_options.vu1 = PORT_VU1_HLE; /* the same results as the interpreter, to the bit, in a fifth of the time */
    for (i = 1; i < argc; i++) {
        const char *option = argv[i];
        const char *value = i + 1 < argc ? argv[i + 1] : NULL;

        if (strcmp(option, "--no-audio") == 0) {
            port_options.no_audio = 1;
            continue;
        }
        if (strcmp(option, "--fast") == 0) {
            port_options.fast = 1;
            continue;
        }
        if (strcmp(option, "--headless") == 0) {
            port_options.headless = 1;
            continue;
        }
        if (strcmp(option, "--no-gs") == 0) {
            port_options.no_gs = 1;
            continue;
        }
        if (strcmp(option, "--ps2-scanout") == 0) {
            port_options.deinterlace = port_options.progressive = port_options.anti_blur = port_options.adapt_width = 0;
            port_options.whole_frame = 0;
            port_options.seamless_scroll = 0;
            port_options.flicker_filter = port_options.flicker_filter_forced = 1;
            continue;
        }
        if (strcmp(option, "--interlaced-menus") == 0) {
            port_options.interlaced_menus = port_options.interlaced_menus_forced = 1;
            continue;
        }
        if (strcmp(option, "--flicker-filter") == 0) {
            port_options.flicker_filter = port_options.flicker_filter_forced = 1;
            continue;
        }
        if (strcmp(option, "--no-deinterlace") == 0) {
            port_options.deinterlace = 0;
            continue;
        }
        if (strcmp(option, "--no-progressive") == 0) {
            port_options.progressive = 0;
            continue;
        }
        if (strcmp(option, "--no-anti-blur") == 0) {
            port_options.anti_blur = 0;
            continue;
        }
        if (strcmp(option, "--no-adapt-width") == 0) {
            port_options.adapt_width = 0;
            continue;
        }
        if (strcmp(option, "--no-whole-frame") == 0) {
            port_options.whole_frame = 0;
            continue;
        }
        if (strcmp(option, "--no-seamless-scroll") == 0) {
            port_options.seamless_scroll = 0;
            continue;
        }
        if (strcmp(option, "--widescreen") == 0 || strcmp(option, "--widescreen-hud-centred") == 0) {
            port_options.widescreen = PORT_SHAPE_16_9;
            port_options.widescreen_forced = 1;
            if (strcmp(option, "--widescreen-hud-centred") == 0) {
                port_options.widescreen_hud = PORT_HUD_CENTRED;
            }
            continue;
        }
        if (strncmp(option, "--widescreen=", 13) == 0) {
            int shape = port_shape_from_name(option + 13);

            if (shape < 0) {
                fprintf(stderr, "--widescreen= wants off, 16:9, 16:10, 21:9, 32:9 or fill, not %s\n", option + 13);
                exit(2);
            }
            port_options.widescreen = shape;
            port_options.widescreen_forced = 1;
            continue;
        }
        if (strcmp(option, "--native-widescreen") == 0 || strcmp(option, "--no-native-widescreen") == 0) {
            port_options.native_widescreen = strcmp(option, "--native-widescreen") == 0;
            port_options.native_widescreen_forced = 1;
            continue;
        }
        if (strcmp(option, "--invincible") == 0) {
            port_options.invincible = 1;
            continue;
        }
        if (strcmp(option, "--cinematic-camera") == 0) {
            port_cinematic_set_enabled(1);
            continue;
        }
        if (strcmp(option, "--enemies-ignore") == 0) {
            port_enemies_ignore_set(1);
            continue;
        }
        if (strcmp(option, "--test-dma-wait") == 0) {
            port_options.test_dma_wait = 1;
            continue;
        }
        if (strcmp(option, "--myus-necklace") == 0) {
            port_options.myus_necklace = port_options.myus_necklace_forced = 1;
            continue;
        }
        if (port_automap_option(argc, argv, &i)) { /* the automap mod (port/platform/automap.c) */
            continue;
        }
        if (port_hands_option(argc, argv, &i)) { /* the hands mod (port/platform/hands.c) */
            continue;
        }
        if (strcmp(option, "--no-hit-jolt") == 0) {
            port_options.no_hit_jolt = port_options.no_hit_jolt_forced = 1;
            continue;
        }
        if (strcmp(option, "--auto-loot-gold") == 0) {
            port_options.auto_loot_gold = port_options.auto_loot_gold_forced = 1;
            continue;
        }
        if (strcmp(option, "--extended-stats") == 0) { /* the extended stats mod (port/include/port/stats.h) */
            port_stats_options.on = port_stats_options.forced = 1;
            continue;
        }
        if (strcmp(option, "--show-fps") == 0) {
            port_options.show_fps = port_options.show_fps_forced = 1;
            continue;
        }
        if (strcmp(option, "--tearing") == 0) {
            port_options.tearing = port_options.tearing_forced = 1;
            continue;
        }
        if (strcmp(option, "--adaptive-sync") == 0) {
            port_options.adaptive_sync = port_options.adaptive_sync_forced = 1;
            continue;
        }
        if (strcmp(option, "--stats") == 0) {
            port_options.stats = 1;
            continue;
        }
        if (strcmp(option, "--help") == 0 || strcmp(option, "-h") == 0 || value == NULL) {
            usage(argv[0]);
        }
        i++;
        if (strcmp(option, "--disc") == 0) {
            port_options.disc = value;
        } else if (strcmp(option, "--fov") == 0) {
            char *end;
            long fov = strtol(value, &end, 10);

            if (end == value || *end != 0 || fov < 30 || fov > 120) {
                fprintf(stderr, "--fov wants 30 to 120 degrees, not %s\n", value);
                exit(2);
            }
            port_options.fov = (int)fov;
            port_options.fov_forced = 1;
        } else if (strcmp(option, "--renderer") == 0) {
            if (strcmp(value, "gs") == 0) {
                port_options.renderer = PORT_RENDERER_GS;
            } else if (strcmp(value, "pc") == 0) {
                port_options.renderer = PORT_RENDERER_PC;
            } else if (strcmp(value, "scene") == 0) {
                port_options.renderer = PORT_RENDERER_SCENE;
            } else if (strcmp(value, "native") == 0 || strcmp(value, "modern") == 0 || strcmp(value, "fast") == 0) {
                port_options.renderer = PORT_RENDERER_SCENE;
                fprintf(stderr, "[options] --renderer %s: the scene renderer draws now\n", value);
            } else {
                fprintf(stderr, "--renderer wants scene, pc or gs, not %s\n", value);
                exit(2);
            }
        } else if (strcmp(option, "--presenter") == 0) {
            if (strcmp(value, "sdl") == 0) {
                port_options.presenter = PORT_PRESENTER_SDL;
            } else if (strcmp(value, "vulkan") == 0) {
                port_options.presenter = PORT_PRESENTER_VULKAN;
            } else {
                fprintf(stderr, "--presenter wants sdl or vulkan, not %s\n", value);
                exit(2);
            }
            port_options.presenter_forced = 1;
        } else if (strcmp(option, "--native-scale") == 0) {
            port_options.native_scale = strcmp(value, "auto") == 0 ? 0 : atoi(value);
            if ((port_options.native_scale < 1 && strcmp(value, "auto") != 0) || port_options.native_scale > 4) {
                fprintf(stderr, "--native-scale wants auto or 1 to 4, not %s\n", value);
                exit(2);
            }
            port_options.native_scale_forced = 1;
        } else if (strcmp(option, "--present-scaling") == 0) {
            port_options.present_scaling = strcmp(value, "sharp") == 0    ? PORT_SCALING_SHARP
                                           : strcmp(value, "smooth") == 0 ? PORT_SCALING_SMOOTH
                                           : strcmp(value, "best") == 0   ? PORT_SCALING_BEST
                                                                          : -2;
            if (port_options.present_scaling == -2) {
                fprintf(stderr, "--present-scaling wants sharp, smooth or best, not %s\n", value);
                exit(2);
            }
        } else if (strcmp(option, "--screen-shader") == 0) {
            port_options.screen_shader = port_screen_shader_from_name(value);
            if (port_options.screen_shader < 0) {
                fprintf(stderr, "--screen-shader wants off, scanlines, crt, crt_curved or crt_hyllian, not %s\n", value);
                exit(2);
            }
        } else if (strcmp(option, "--present-sharpen") == 0) {
            port_options.present_sharpen = (float)atof(value);
            if (port_options.present_sharpen < 0 || port_options.present_sharpen > 1) {
                fprintf(stderr, "--present-sharpen wants 0 to 1, not %s\n", value);
                exit(2);
            }
        } else if (strcmp(option, "--dump-present") == 0) {
            if (sscanf(value, "%dx%d", &port_options.dump_present_width, &port_options.dump_present_height) != 2 ||
                port_options.dump_present_width < 16 || port_options.dump_present_height < 16 ||
                port_options.dump_present_width > 8192 || port_options.dump_present_height > 8192) {
                fprintf(stderr, "--dump-present wants WIDTHxHEIGHT, not %s\n", value);
                exit(2);
            }
        } else if (strcmp(option, "--frame-rate") == 0) {
            port_options.frame_rate = strcmp(value, "monitor") == 0    ? PORT_FRAME_RATE_MONITOR
                                      : strcmp(value, "unlocked") == 0 ? PORT_FRAME_RATE_UNLOCKED
                                                                       : atoi(value);
            if (port_options.frame_rate != PORT_FRAME_RATE_MONITOR && port_options.frame_rate != PORT_FRAME_RATE_UNLOCKED &&
                (port_options.frame_rate < 30 || port_options.frame_rate >= PORT_FRAME_RATE_MONITOR)) {
                fprintf(stderr, "--frame-rate wants 30 or more (30, 60, 120, 144, 240 ...), monitor or unlocked, not %s\n",
                        value);
                exit(2);
            }
            port_options.frame_rate_forced = 1;
        } else if (strcmp(option, "--door-speed") == 0) {
            char *end;
            long speed = strtol(value, &end, 10);

            if (end == value || *end != 0 || speed < 1 || speed > 8) {
                fprintf(stderr, "--door-speed wants 2 to 8, or 1 for the PS2's, not %s\n", value);
                exit(2);
            }
            port_options.door_speed = (int)speed;
            port_options.door_speed_forced = 1;
        } else if (strcmp(option, "--game-speed") == 0) {
            char *end;
            double speed = strtod(value, &end);

            if (end == value || *end != 0 || !(speed >= PORT_GAME_SPEED_LOW && speed <= PORT_GAME_SPEED_HIGH)) {
                fprintf(stderr, "--game-speed wants 1 to 2 (1.25: a quarter faster), not %s\n", value);
                exit(2);
            }
            port_options.game_speed = (float)speed;
            port_options.game_speed_forced = 1;
        } else if (strcmp(option, "--frame-rate-cap") == 0) {
            port_options.frame_rate_cap = atoi(value);
            if (port_options.frame_rate_cap != 0 && (port_options.frame_rate_cap < 60 || port_options.frame_rate_cap >= PORT_FRAME_RATE_MONITOR)) {
                fprintf(stderr, "--frame-rate-cap wants 60 or more, or 0 for none, not %s\n", value);
                exit(2);
            }
        } else if (strcmp(option, "--draw-distance") == 0) {
            port_options.draw_distance = port_draw_distance_parse(value);
            if (port_options.draw_distance < 0) {
                fprintf(stderr, "--draw-distance wants 1, 1.5, 2, 4 or max, not %s\n", value);
                exit(2);
            }
            port_options.draw_distance_forced = 1;
        } else if (strcmp(option, "--draw-distance-sky") == 0) {
            if (strcmp(value, "push") == 0) {
                port_options.draw_distance_sky = 1;
            } else if (strcmp(value, "ps2") == 0) {
                port_options.draw_distance_sky = 0;
            } else {
                fprintf(stderr, "--draw-distance-sky wants ps2 or push, not %s\n", value);
                exit(2);
            }
            port_options.draw_distance_sky_forced = 1;
        } else if (strcmp(option, "--antialias") == 0) {
            port_options.antialias = port_antialias_from_name(value);
            if (port_options.antialias < 0) {
                fprintf(stderr, "--antialias wants off, fxaa, smaa or smaa_t2x, not %s\n", value);
                exit(2);
            }
            port_options.antialias_forced = 1;
        } else if (strcmp(option, "--native-lod") == 0) {
            if (strcmp(value, "ps2") == 0) {
                port_options.native_lod = 0;
            } else if (strcmp(value, "scale") == 0) {
                port_options.native_lod = 1;
            } else if (strcmp(value, "full") == 0) {
                port_options.native_lod = 2;
            } else {
                fprintf(stderr, "--native-lod wants scale, ps2 or full, not %s\n", value);
                exit(2);
            }
            port_options.native_lod_forced = 1;
        } else if (strcmp(option, "--native-aniso") == 0) {
            port_options.native_aniso = atoi(value);
            if (port_options.native_aniso != 1 && port_options.native_aniso != 2 && port_options.native_aniso != 4 &&
                port_options.native_aniso != 8 && port_options.native_aniso != 16) {
                fprintf(stderr, "--native-aniso wants 1, 2, 4, 8 or 16, not %s\n", value);
                exit(2);
            }
            port_options.native_aniso_forced = 1;
        } else if (strcmp(option, "--native-2d") == 0) {
            if (strcmp(value, "ps2") == 0) {
                port_options.native_2d = 0;
            } else if (strcmp(value, "smooth") == 0) {
                port_options.native_2d = 1;
            } else {
                fprintf(stderr, "--native-2d wants smooth or ps2, not %s\n", value);
                exit(2);
            }
            port_options.native_2d_forced = 1;
        } else if (strcmp(option, "--font") == 0) {
            if (strcmp(value, "ps2") == 0) {
                port_options.font = 0;
            } else if (strcmp(value, "sharp") == 0) {
                port_options.font = 1;
            } else {
                fprintf(stderr, "--font wants sharp or ps2, not %s\n", value);
                exit(2);
            }
            port_options.font_forced = 1;
        } else if (strcmp(option, "--language") == 0) {
            DiscLanguage language;

            if (!disc_language_from_code(value, &language)) {
                fprintf(stderr, "--language wants en, fr, de, it, es or ja, not %s\n", value);
                exit(2);
            }
            port_options.language = value;
            port_options.language_forced = 1;
        } else if (strcmp(option, "--glyphs") == 0) {
            port_options.glyphs = port_glyphs_from_name(value);
            if (port_options.glyphs < 0) {
                fprintf(stderr, "--glyphs wants auto, original, playstation, xbox or keyboard, not %s\n", value);
                exit(2);
            }
            port_options.glyphs_forced = 1;
        } else if (strcmp(option, "--scene-depth") == 0) {
            port_options.scene_depth = port_scene_depth_from_name(value);
            if (port_options.scene_depth < 0) {
                fprintf(stderr, "--scene-depth wants high, medium, low or unsettled, not %s\n", value);
                exit(2);
            }
            port_options.scene_depth_forced = 1;
        } else if (strcmp(option, "--native-draw") == 0) {
            int bits = port_native_draw_parse(value);

            if (bits < 0) {
                fprintf(stderr, "--native-draw wants off, on or a list of map, models, skinned (entities), arm, sky, effects, "
                                "shadows, reflection, water, passes, items, objects, picked, gold; not %s\n", value);
                exit(2);
            }
            port_options.native_draw = bits;
            port_options.native_draw_forced = 1;
        } else if (strcmp(option, "--native-wave-uvs") == 0) {
            if (strcmp(value, "ps2") == 0) {
                port_options.native_wave_uvs = PORT_WAVE_UVS_PS2;
            } else if (strcmp(value, "gpu") == 0) {
                port_options.native_wave_uvs = PORT_WAVE_UVS_GPU;
            } else if (strcmp(value, "cpu") == 0) {
                port_options.native_wave_uvs = PORT_WAVE_UVS_CPU;
            } else if (strcmp(value, "late") == 0) {
                port_options.native_wave_uvs = PORT_WAVE_UVS_LATE;
            } else {
                fprintf(stderr, "--native-wave-uvs wants ps2, gpu, cpu or late, not %s\n", value);
                exit(2);
            }
        } else if (strcmp(option, "--sky") == 0) {
            if (strcmp(value, "ps2") == 0) {
                port_options.native_sky = PORT_SKY_PS2;
            } else if (strcmp(value, "modern") == 0) {
                port_options.native_sky = PORT_SKY_MODERN;
            } else {
                fprintf(stderr, "--sky wants modern or ps2, not %s\n", value);
                exit(2);
            }
            port_options.native_sky_forced = 1;
        } else if (strcmp(option, "--reflection-clip") == 0) {
            if (strcmp(value, "on") != 0 && strcmp(value, "off") != 0) {
                fprintf(stderr, "--reflection-clip wants on or off, not %s\n", value);
                exit(2);
            }
            port_options.reflection_clip = strcmp(value, "on") == 0;
            port_options.reflection_clip_forced = 1;
        } else if (strcmp(option, "--arachnophobia") == 0) {
            if (strcmp(value, "on") != 0 && strcmp(value, "off") != 0) {
                fprintf(stderr, "--arachnophobia wants on or off, not %s\n", value);
                exit(2);
            }
            port_options.arachnophobia = strcmp(value, "on") == 0;
            port_options.arachnophobia_forced = 1;
        } else if (strcmp(option, "--native-layer-z") == 0) {
            if (strcmp(value, "ps2") == 0) {
                port_options.native_layer_z = 0;
            } else if (strcmp(value, "tolerant") == 0) {
                port_options.native_layer_z = 1;
            } else {
                fprintf(stderr, "--native-layer-z wants tolerant or ps2, not %s\n", value);
                exit(2);
            }
            port_options.native_layer_z_forced = 1;
        } else if (strcmp(option, "--vu1") == 0) {
            if (strcmp(value, "interp") == 0) {
                port_options.vu1 = PORT_VU1_INTERP;
            } else if (strcmp(value, "hle") == 0) {
                port_options.vu1 = PORT_VU1_HLE;
            } else if (strcmp(value, "check") == 0) {
                port_options.vu1 = PORT_VU1_CHECK;
            } else {
                fprintf(stderr, "--vu1 wants interp, hle or check, not %s\n", value);
                exit(2);
            }
        } else if (strcmp(option, "--frames") == 0) {
            port_options.frames = strtoll(value, NULL, 0);
        } else if (strcmp(option, "--input") == 0) {
            port_options.input = value;
        } else if (strcmp(option, "--log") == 0) {
            port_options.log = value;
        } else if (strcmp(option, "--clock") == 0) {
            parse_clock(value);
        } else if (strcmp(option, "--host-dir") == 0) {
            port_options.host_dir = value;
        } else if (strcmp(option, "--dump-frames") == 0) {
            port_options.dump_frames = value;
        } else if (strcmp(option, "--audio-dump") == 0) {
            port_options.audio_dump = value;
        } else if (strcmp(option, "--record-input") == 0) {
            port_options.record_input = value;
        } else if (strcmp(option, "--saves") == 0) {
            port_options.saves = value;
        } else if (strcmp(option, "--import-card") == 0) {
            import_card = value;
        } else if (strcmp(option, "--mods") == 0) {
            port_options.mods = value;
        } else if (strcmp(option, "--controls") == 0) {
            /* (gone in November 2026: one set of controls, port/sdk/controls.c; still taken, so old scripts run) */
            fprintf(stderr, "[port] --controls %s: there are no layouts any more; ignored\n", value);
        } else if (strcmp(option, "--dump-dir") == 0) {
            port_options.dump_dir = value;
        } else if (strcmp(option, "--state-save-at") == 0) {
            port_options.state_save_at = value;
        } else if (strcmp(option, "--state-load") == 0) {
            port_options.state_load = value;
        } else if (strcmp(option, "--quick-save-at") == 0) {
            port_options.quick_save_at = value;
        } else if (strcmp(option, "--quick-load") == 0) {
            port_options.quick_load = value;
        } else if (strcmp(option, "--cheats") == 0) {
            if (!parse_cheats(value)) {
                usage(argv[0]);
            }
        } else if (strcmp(option, "--teleport") == 0) {
            port_options.teleport = value;
        } else if (strcmp(option, "--gs-capture-at") == 0) {
            gs_capture_at = value;
        } else if (strcmp(option, "--profile-at") == 0) {
            if (!port_profile_run_at(value)) {
                usage(argv[0]);
            }
        } else if (strcmp(option, "--flash-recorder") == 0) {
            if (!parse_flash_recorder(value)) {
                usage(argv[0]);
            }
        } else if (strcmp(option, "--fpu-round") == 0) {
            if (strcmp(value, "zero") != 0 && strcmp(value, "nearest") != 0) {
                usage(argv[0]);
            }
            port_fpu_round_nearest = strcmp(value, "nearest") == 0;
        } else {
            usage(argv[0]);
        }
    }
    /* the disc the player chose in the menu's Language row before this program started itself again
       (port_game_restart_on_disc): beats --disc and KF4_DISC */
    const char *chosen = getenv("KF4_DISC_CHOSEN");
    if (chosen != NULL && chosen[0] != 0) {
        port_options.disc = chosen;
    }
    if (port_options.disc == NULL && import_card == NULL) {
        fprintf(stderr, "kf4 needs your own King's Field IV disc: --disc <image.iso, image.chd or folder> (or KF4_DISC)\n");
        usage(argv[0]);
    }
}

static const char *const draw_distance_names[PORT_DRAW_DISTANCE_COUNT] = {"1", "1.5", "2", "4", "max"};
static const float draw_distance_factors[PORT_DRAW_DISTANCE_COUNT] = {1.0f, 1.5f, 2.0f, 4.0f,
                                                                      PORT_DRAW_DISTANCE_MAX_FOG};

int port_draw_distance_parse(const char *name) {
    int i;

    for (i = 0; i < PORT_DRAW_DISTANCE_COUNT; i++) {
        if (strcmp(name, draw_distance_names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

const char *port_draw_distance_name(int level) {
    return level >= 0 && level < PORT_DRAW_DISTANCE_COUNT ? draw_distance_names[level] : draw_distance_names[0];
}

float port_draw_distance(void) {
    int level = port_options.draw_distance;

    return level > 0 && level < PORT_DRAW_DISTANCE_COUNT ? draw_distance_factors[level] : 1.0f;
}

int port_draw_distance_sky(void) {
    return port_options.draw_distance_sky != 0;
}

float port_draw_distance_far(void) {
    float factor = port_draw_distance();

    return factor > 16.0f ? 16.0f : factor;
}

int port_myus_necklace(void) {
    return port_options.myus_necklace != 0;
}

int port_no_hit_jolt(void) {
    return port_options.no_hit_jolt != 0;
}

/* --cheats spells,equipment,items,magic or all: 0 for a word it does not know */
static int parse_cheats(const char *list) {
    static const struct {
        const char *name;
        int bits;
    } names[] = {{"spells", PORT_CHEAT_SPELLS}, {"spells1", PORT_CHEAT_SPELLS | 0x100}, {"spells2", PORT_CHEAT_SPELLS | 0x200},
                 {"spells3", PORT_CHEAT_SPELLS | 0x300}, {"equipment", PORT_CHEAT_EQUIPMENT}, {"items", PORT_CHEAT_ITEMS},
                 {"magic", PORT_CHEAT_MAGIC},
                 {"all", PORT_CHEAT_SPELLS | PORT_CHEAT_EQUIPMENT | PORT_CHEAT_ITEMS | PORT_CHEAT_MAGIC}};
    const char *at = list;

    while (*at != 0) {
        size_t length = strcspn(at, ",");
        size_t i;
        int found = 0;

        for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
            if (strlen(names[i].name) == length && strncmp(at, names[i].name, length) == 0) {
                if (names[i].bits >> 8) {
                    port_cheat_set_spell_level(names[i].bits >> 8);
                }
                port_cheat_request(names[i].bits & 0xFF);
                found = 1;
            }
        }
        if (!found) {
            return 0;
        }
        at += length;
        if (*at == ',') {
            at++;
        }
    }
    return 1;
}

int port_invincible(void) {
    return port_options.invincible != 0 || port_cinematic_flying(); /* (nothing hurts the flying camera) */
}

int port_native_draw(int kind) {
    return (port_options.native_draw & kind) != 0 && port_gs_native_draws_now();
}

int port_native_wave_uvs(void) {
    return port_options.native_wave_uvs;
}

int port_native_sky(void) {
    return port_options.native_sky;
}

int port_reflection_clip(void) {
    return port_options.reflection_clip;
}

int port_arachnophobia(void) {
    return port_options.arachnophobia;
}

int port_test_dma_wait(void) {
    return port_options.test_dma_wait;
}

/* --native-draw's value: off, on, or a comma-separated list of kinds; -1 if it is none of those */
int port_native_draw_parse(const char *value) {
    static const struct {
        const char *name;
        int bits;
    } kinds[] = {{"map", PORT_ND_MAP}, {"models", PORT_ND_MODELS}, {"skinned", PORT_ND_SKINNED}, {"entities", PORT_ND_SKINNED}, {"arm", PORT_ND_ARM},
                 {"sky", PORT_ND_SKY}, {"effects", PORT_ND_EFFECTS}, {"shadows", PORT_ND_SHADOWS},
                 {"reflection", PORT_ND_REFLECTION}, {"water", PORT_ND_WATER}, {"passes", PORT_ND_PASSES},
                 {"items", PORT_ND_ITEMS},
                 {"objects", PORT_ND_OBJECTS}, {"picked", PORT_ND_PICKED}, {"gold", PORT_ND_GOLD},
                 {"on", PORT_ND_ACCEPTED}}; /* ("on,passes": the accepted kinds and more) */
    const char *at = value;
    int bits = 0;

    if (strcmp(value, "off") == 0) {
        return 0;
    }
    if (strcmp(value, "on") == 0) {
        return PORT_ND_ACCEPTED;
    }
    while (*at) {
        size_t length = strcspn(at, ",");
        size_t i;
        int found = 0;

        for (i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
            if (strlen(kinds[i].name) == length && strncmp(at, kinds[i].name, length) == 0) {
                bits |= kinds[i].bits;
                found = 1;
            }
        }
        if (!found) {
            return -1;
        }
        at += length;
        if (*at == ',') {
            at++;
        }
    }
    return bits;
}

/* ---- The log ---------------------------------------------------------------------------------- */
int port_log_enabled(void) {
    return log_file != NULL;
}

/* (both format in the host's float mode: they are called from the game's threads) */
void port_log(const char *fmt, ...) {
    va_list args;
    uint32_t mode;

    if (log_file == NULL) {
        return;
    }
    mode = port_host_float_begin();
    va_start(args, fmt);
    vfprintf(log_file, fmt, args);
    va_end(args);
    fputc('\n', log_file);
    port_host_float_end(mode);
}

void port_event(const char *fmt, ...) {
    va_list args;
    uint32_t mode = port_host_float_begin();

    va_start(args, fmt);
    port_debug_note_event(port_vblank_count(), fmt, args); /* F10's last events (port/debug/debug.c) */
    va_end(args);
    if (log_file != NULL) {
        fprintf(log_file, "%llu event: ", (unsigned long long)port_vblank_count());
        va_start(args, fmt);
        vfprintf(log_file, fmt, args);
        va_end(args);
        fputc('\n', log_file);
    }
    port_host_float_end(mode);
}

static void open_log(void) {
    if (port_options.log == NULL) {
        return;
    }
    if (strcmp(port_options.log, "-") == 0) {
        log_file = stderr;
        return;
    }
    log_file = fopen(port_options.log, "w");
    if (log_file == NULL) {
        fprintf(stderr, "cannot write the log %s\n", port_options.log);
        exit(2);
    }
    setvbuf(log_file, NULL, _IOLBF, 0); /* whole lines, so a fatal error leaves the log up to it */
}

static void close_log(void) {
    if (log_file != NULL && log_file != stderr) {
        fclose(log_file);
    }
    log_file = NULL;
}

/* ---- --stats ---------------------------------------------------------------------------------- */
static double start_seconds;

static void drained(void *unused) {
    (void)unused;
}

static int stats_printed;

static void print_stats(void) {
    if (stats_printed) {
        return;
    }
    stats_printed = 1;
    uint32_t mode = port_host_float_begin(); /* (at exit, which the game's thread may call) */
    double per_second = port_ticks_per_second();
    double vu1 = (double)port_stats.vu1_ticks / per_second;

    /* the controller's thread finishes what the game started first, so the counts are the same
       every run */
    port_dmac_call(drained, NULL);
    fprintf(stderr, "[stats] wall %.3f s\n", port_wall_seconds() - start_seconds);
    port_gs_print_stats();
    if (port_frame_interp()) {
        port_interp_print_stats();
    }
    if (port_whole_frame()) {
        fprintf(stderr, "[stats] whole frames: %llu fields drawn again for the other field\n",
                (unsigned long long)port_field_frames_replays());
    }
    port_video_print_stats();
    fprintf(stderr, "[stats] VU1 %.3f s: %llu runs, %llu instructions (%.2f ns each)\n", vu1,
            (unsigned long long)port_stats.vu1_runs, (unsigned long long)port_stats.vu1_insns,
            port_stats.vu1_insns ? vu1 * 1e9 / (double)port_stats.vu1_insns : 0.0);
    if (port_options.vu1 == PORT_VU1_HLE) {
        fprintf(stderr, "[stats] VU1 HLE: %llu of the runs, %.3f s of the time\n",
                (unsigned long long)port_stats.vu1_hle_runs, (double)port_stats.vu1_hle_ticks / per_second);
    } else if (port_options.vu1 == PORT_VU1_CHECK) {
        fprintf(stderr, "[stats] VU1 check: %llu runs compared, %llu differ\n",
                (unsigned long long)port_vu1_check_runs, (unsigned long long)port_vu1_check_differ);
    }
    fprintf(stderr, "[stats] GIF hand-off %.3f s, vsync %.3f s\n", (double)port_stats.gif_ticks / per_second,
            (double)port_stats.vsync_ticks / per_second);
    fprintf(stderr, "[stats] VU1 cycles %llu, PATH1 hash %016llx\n",
            (unsigned long long)port_stats.vu1_cycles, (unsigned long long)port_stats.path1_hash);
    port_host_float_end(mode);
}

/* --stats printed now, once (the exit handler then prints nothing): before a run's own exit, while the renderer's
   Vulkan device is still whole. Exit's handlers run after the statics of Vulkan layers and drivers made since this
   was registered are gone, and the PC renderer's GPU times wait for the device. */
void port_print_stats(void) {
    if (port_options.stats) {
        print_stats();
    }
}

/* The save folder: --saves, or saves in the data folder */
static void open_save_folder(void) {
    char folder[1024];

    if (port_options.saves != NULL) {
        port_saves_open(port_options.saves);
        return;
    }
    snprintf(folder, sizeof(folder), "%s/saves", port_data_dir());
    port_saves_open(folder);
}

static const char *read_env(const char *name) {
    return getenv(name);
}

/* The clock's cost a read, for a player's log (port_clock_cost: a Windows forced onto the HPET slows every thread) */
static void log_clock_cost(void) {
    const PortClockCost clock = port_clock_cost();

    fprintf(stderr, "[kf4] the clock: %.0f ns a read, its counter at %.3f MHz\n", clock.read_ns, clock.counter_mhz);
    if (clock.read_ns >= PORT_CLOCK_SLOW_NS) {
        fprintf(stderr, "[kf4] THE CLOCK IS SLOW TO READ on this PC: every thread of the game reads it often and runs "
                        "slower. On Windows this is the HPET forced on: in an administrator's command prompt, "
                        "\"bcdedit /deletevalue useplatformclock\", then restart.\n");
    }
}

/* The system's language as a two-letter code ("fr"), for a disc with several when neither the command line nor the
   settings name one; NULL when it cannot be told */
static const char *system_language(void) {
    static char code[3];
#ifdef _WIN32
    wchar_t name[LOCALE_NAME_MAX_LENGTH];

    if (GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH) < 3) {
        return NULL;
    }
    code[0] = (char)name[0];
    code[1] = (char)name[1];
#else
    const char *names[] = {getenv("LC_ALL"), getenv("LC_MESSAGES"), getenv("LANG")};
    const char *name = NULL;

    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]) && name == NULL; i++) {
        if (names[i] != NULL && names[i][0] != 0) {
            name = names[i];
        }
    }
    if (name == NULL || strlen(name) < 2) {
        return NULL;
    }
    code[0] = name[0];
    code[1] = name[1];
#endif
    code[2] = 0;
    {
        DiscLanguage language;

        return disc_language_from_code(code, &language) ? code : NULL;
    }
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    port_name_thread("kf4"); /* (the game's thread: Linux names it after the program, Windows not at all) */
#ifdef __APPLE__
    port_vulkan_choose_library(); /* (before anything loads Vulkan: MoltenVK, beside the program or Homebrew's) */
#endif
    parse_options(argc, argv);
#ifdef _WIN32
    SetUnhandledExceptionFilter(crash_report);
#endif
    port_int_divide_init(); /* INT_MIN / -1 as the EE gives it */
    data_dir_move_old_folders(data_dir_this_system(), read_env); /* from the old name, darker-reality, before any use */
    if (port_options.mods == NULL && (port_options.headless || port_options.input != NULL) &&
        getenv("KF4_READ_SETTINGS") == NULL && getenv("KF4_OVERLAY_SHOT") == NULL) {
        /* a scripted run (a pad script, or headless) has no mods unless --mods names a folder, as it reads no
           settings.json (port/overlay/settings.c): the tests and picture comparisons play the disc as it is */
        port_options.mods = "none";
    }
    port_mods_scan(port_options.mods); /* the mods' mod.json: their keys named before the bindings are read */
    port_settings_load(); /* settings.json, where the command line left an option alone */
    if (import_card != NULL) {
        open_save_folder();
        exit(port_saves_import_card(import_card) > 0 ? 0 : 1);
    }
    start_seconds = port_wall_seconds();
    open_log();
    atexit(close_log);
    if (!port_build_optimized) {
        fprintf(stderr, "[kf4] THIS BUILD IS NOT OPTIMIZED: it runs several times slower and stutters. Build with "
                        "CMAKE_BUILD_TYPE RelWithDebInfo or Release (the presets and the launcher do).\n");
    }
    port_play_process();
    port_play_thread(); /* (the game's thread) */
    log_clock_cost();
    port_gs_find_vulkan_layers(); /* (before any thread: it sets the Vulkan loader's variables) */
    if (port_options.stats) {
        atexit(print_stats); /* (a run's own end prints them before exit: port_print_stats) */
    }
    port_frame_profiler_start(); /* KF4_PROFILE, KF4_PROFILE_OUT, KF4_PROFILE_SPIKE */
    atexit(port_frame_profiler_stop);
    port_memory_init();
    port_address_init();
    port_disc_open(port_options.disc, port_options.language != NULL && port_options.language[0] != 0
                                          ? port_options.language
                                          : system_language());
    port_disc_fixes_apply(); /* another release's data made the USA release's where it is not language */
    port_mods_open(port_options.mods); /* replacement files and text, read in place of the disc's */
    port_mod_plugins_load(); /* the mods' plugins (port/include/port/mod_api.h) */
    open_save_folder();
    port_kernel_init();
    port_dmac_start();
    port_debug_init(gs_capture_at); /* before the GS: a capture asked for makes a --headless run draw */
    port_video_open_window(); /* (before the GS: the PC renderer chooses a GPU that can present to it) */
    port_gs_init();
    port_pad_init();
    port_video_init();
    port_audio_init();
    port_state_init();
    port_quick_init();
    port_teleport_init();
    fprintf(stderr, "[port] game RAM at %p, running the game\n", (void *)ee_ram);
    return port_kernel_run(kf4_game_main);
}
