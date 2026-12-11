/* The program's own symbols (its functions and globals), read from its ELF symbol table (/proc/self/exe), for
   telling what an address in the program's image points at in terms that survive a rebuild: a symbol's name and
   the offset into it. The event log's (game/event_log.c: a creature's attack by its function's name), and nothing
   that plays.

   Linux (ELF) only; elsewhere, and in a program without its symbol table (stripped), there are none and every
   lookup gives NULL. Read at the first lookup; any thread after that. */
#ifndef PORT_IMAGE_SYMBOLS_H
#define PORT_IMAGE_SYMBOLS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *name;   /* (for as long as the program runs) */
    uintptr_t start;    /* where it is in this run */
    size_t size;        /* 0 for a symbol without one (it holds its start only) */
    uint64_t name_hash; /* XXH64 of its name, seed 0: the same in every build */
} ImageSymbol;

/* The symbol that holds `address` (start <= address < start + size), or NULL. Of several at one address, the one
   whose name sorts first, so that two builds pick the same. */
const ImageSymbol *port_image_symbol_at(uintptr_t address);

/* The span the symbols cover: 1 and [*low, *high), or 0 when there are none */
int port_image_symbol_span(uintptr_t *low, uintptr_t *high);

#ifdef __cplusplus
}
#endif

#endif
