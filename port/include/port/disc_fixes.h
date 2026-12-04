/* The data fixes (docs/port/DISCS.md): what turns another release's archive members into the USA release's,
   wherever they are not language, so that every disc plays as our build of the USA release. The fixes are made by
   tools/make_disc_fixes.py from the discs (port/platform/disc_fixes_data.h): a few bytes and copies each, never a
   member. A fix applies only to the member whose hash it names, and what it makes is checked against the hash it must
   have before the game is given it (through port_disc_replace_member, as mods are).

   Main thread, at start, after port_disc_open and before the mods (port/platform/main_host.c). */
#ifndef PORT_DISC_FIXES_H
#define PORT_DISC_FIXES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* One step of a fix: `length` bytes from the member (widened) at `source_offset`, or `data` when it is not NULL */
typedef struct {
    uint32_t source_offset;
    uint32_t length;
    const unsigned char *data;
} DiscFixStep;

/* A release's records whose name field is narrower than the USA release's: each record's name made `to` bytes wide
   with 0xFFFF codes (the end code), the rest moved after it and cut to the record's size. record 0: no widening. */
typedef struct {
    uint32_t record;
    uint32_t from;
    uint32_t to;
} DiscFixWiden;

typedef struct {
    const char *member;      /* "param/chr.prm" */
    uint64_t input_hash;     /* disc_fix_hash of the member it applies to */
    uint32_t input_size;
    uint64_t output_hash;    /* of what it makes: the names left out where it widens (they stay the disc's) */
    uint32_t output_size;
    DiscFixWiden widen;
    const DiscFixStep *steps;
    int step_count;
} DiscFix;

/* FNV-1a, 64 bits: of every byte, or with widen.record, of every byte outside the records' first widen.to */
uint64_t disc_fix_hash(const unsigned char *data, size_t size, DiscFixWiden names_left_out);

/* Makes a fix's member from the disc's (`size` bytes) into a new allocation, *out_size bytes, freed by the caller;
   NULL when the fix is not this member's (its size or hash), or what it makes is not what it must be */
unsigned char *disc_fix_make(const DiscFix *fix, const unsigned char *member, size_t size, size_t *out_size);

/* Applies every fix whose member the archive played from has, as it is on the disc; logs each */
void port_disc_fixes_apply(void);

#ifdef __cplusplus
}
#endif

#endif
