/* The start of each pass of the game's play loop (GameLoop_Run, 30 a second on the PS2), and what the delta-time
   work's checks do there (docs/plans/delta-time.md, stage 0). Developers' tools, all off unless asked for:

   KF4_STATE_HASH=FILE       a line a pass: the pass (the game's frame_counter), the vblank, and a 64-bit hash
                             (XXH64) of each part of the game's memory: game RAM, the scratchpad, the game's
                             globals with a value (data) and those zeroed at the start (bss). Two runs agree on a pass
                             only if all four do; which part differs says where to look (tools/dt_ramdiff.py).
                             Two runs of one build only: another build moves the functions, so pointers to them
                             differ (compare two builds by their dumps: tools/dt_ramdiff.py --exe-b).
   KF4_STATE_DUMP=N,N,...    the four parts written whole at those passes, into KF4_STATE_DUMP_DIR (default
                             state_dumps/): pass_N.ram, pass_N.spr, pass_N.data, pass_N.bss, and layout.txt (where
                             the globals' parts start in the program, for naming them from its symbols).
   KF4_EVENT_LOG=FILE        a line for each of the game's events, at the game time it happened: hits, damage,
                             deaths, drops, the creatures' states and attacks, effects, sounds, scripts, map changes
                             (game/event_log.c lists them). Read by tools/dt_events.py, which compares two runs'
                             events by kind and time. Uses the mods' hooks: x86-64 builds only.

   A pass starts just after the game counts it (frame_counter++) and before it sends the last pass's drawing: the
   last pass's transfers are done (Packet_WaitForSend ended it), so nothing below the game writes to its memory then
   but the sound's and the disc's threads. The title, the menus' own loops and loading screens are not passes.

   Runs on the game's thread (its EE thread's fiber). */
#ifndef PORT_GAME_PASS_H
#define PORT_GAME_PASS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* GameLoop_Run's call at each pass's start, with the game's frame_counter just counted */
void port_game_pass_begin(uint32_t frame_counter);

/* The game's frame_counter at the last pass begun (0 before the first) */
uint32_t port_game_pass(void);

/* The event log's start, at the first pass (game/event_log.c): its hooks made when KF4_EVENT_LOG names a file */
void kf4_event_log_start(void);

#ifdef __cplusplus
}
#endif

#endif
