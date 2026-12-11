/* The keyed random generator, for tests only (KF4_RAND_KEYED=SEED; docs/plans/delta-time.md 2.5 and V3).

   The game's rand() is the PS2's one sequence: a run that draws once more anywhere gets different numbers
   everywhere after. Two runs at different rates draw differently by design, so to compare them event by event
   (tools/dt_events.py) each draw is given a number of its own instead, from a hash of
     - the seed,
     - the draw's site (the EE address of the code that called rand(): the same in two runs of one build),
     - the whole pass of game time it is drawn in (the pass, and still the whole pass once the game runs by delta
       time: at another rate the same decision lands on a slightly earlier or later update, and must get the same
       number: docs/plans/delta-time.md 2.5),
     - how many draws that site made before at that game time (a loop over the creatures draws for each in turn:
       this count stands for the creature's slot).
   The same decision at the same game time gets the same number at any rate. The numbers are as uniform as rand()'s,
   but not the PS2's: a keyed run is compared with another keyed run, never with the PS2's sequence.

   Off (the default) rand() is the PS2's exactly. The game's thread (rand's only caller). */
#ifndef PORT_RAND_KEYED_H
#define PORT_RAND_KEYED_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 1 when KF4_RAND_KEYED is set (read at the first call) */
int port_rand_keyed_on(void);

/* rand()'s number for a call from `site` (its caller's code address) now: 0 to 0x7FFFFFFF */
int port_rand_keyed_draw(const void *site);

/* The number for one key (pure; tests/rand_keyed_test.c): 0 to 0x7FFFFFFF */
int port_rand_keyed_value(uint64_t seed, uint32_t site, uint32_t game_time, uint32_t draw);

#ifdef __cplusplus
}
#endif

#endif
