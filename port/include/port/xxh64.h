/* XXH64: a fast 64-bit hash of bytes, the reference algorithm's results (port/platform/xxh64.c, tests/xxh64_test.c).
   The state hash's (port/include/port/game_pass.h). Any thread. */
#ifndef PORT_XXH64_H
#define PORT_XXH64_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint64_t port_xxh64(const void *data, size_t size, uint64_t seed);

#ifdef __cplusplus
}
#endif

#endif
