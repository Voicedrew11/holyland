/* The start of the program's state image (port/platform/savestate.c). The build links this object
   first, then the game's objects and ico-audio's, then port/platform/state_end.c: the linker lays
   each object's data and its zeroed data out in that order, so everything those objects keep in
   globals and statics lies between these markers and the end's. */
/* Each at a 64 KB boundary: the game's globals then lie at the same place in their 64 KB in every build, and so at
   the same EE addresses (port/platform/ee_address.c gives them windows that start here), which keeps two builds of
   the same game state the same (docs/plans/delta-time.md V1). */
#if defined(__linux__)
#define STATE_MARKER_ALIGN 65536
#else
#define STATE_MARKER_ALIGN 8192 /* (the most COFF allows; builds are compared on Linux only: tools/dt_ramdiff.py reads ELF) */
#endif
char port_state_data_begin[16] __attribute__((aligned(STATE_MARKER_ALIGN))) = {1};
char port_state_bss_begin[16] __attribute__((aligned(STATE_MARKER_ALIGN)));
