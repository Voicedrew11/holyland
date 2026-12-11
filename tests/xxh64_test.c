/* XXH64 against the reference library's results (libxxhash 0.8.4): every length path (the 32-byte stripes, the
   8-byte words, a 4-byte word, single bytes) and seeds (port/platform/xxh64.c) */
#include <stdio.h>
#include <string.h>

#include "port/xxh64.h"

typedef struct {
    const unsigned char *data;
    size_t size;
    uint64_t seed;
    uint64_t want;
} Case;

static unsigned char ramp3[768];      /* bytes 0..255, three times */
static unsigned char ramp3_tail[779]; /* the same and "xyz12345678" */

int main(void) {
    for (int i = 0; i < 768; i++) {
        ramp3[i] = (unsigned char)i;
        ramp3_tail[i] = (unsigned char)i;
    }
    memcpy(ramp3_tail + 768, "xyz12345678", 11);
    const Case cases[] = {
        {(const unsigned char *)"", 0, 0, 0xef46db3751d8e999ull},
        {(const unsigned char *)"a", 1, 0, 0xd24ec4f1a98c6e5bull},
        {(const unsigned char *)"abc", 3, 0, 0x44bc2cf5ad770999ull},
        {(const unsigned char *)"Nobody inspects the spammish repetition", 39, 0, 0xfbcea83c8a378bf1ull},
        {ramp3, sizeof(ramp3), 0, 0x8e03c838c596036full},
        {ramp3_tail, sizeof(ramp3_tail), 7, 0x7a806cbc42716dedull},
        {(const unsigned char *)"0123456789abcdefg", 17, 0x9E3779B97F4A7C15ull, 0x6085ea357468df0cull},
    };
    int failed = 0;

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        uint64_t got = port_xxh64(cases[i].data, cases[i].size, cases[i].seed);

        if (got != cases[i].want) {
            printf("case %zu (%zu bytes, seed %llx): %016llx, want %016llx\n", i, cases[i].size,
                   (unsigned long long)cases[i].seed, (unsigned long long)got, (unsigned long long)cases[i].want);
            failed++;
        }
    }
    printf("xxh64: %d of %zu failed\n", failed, sizeof(cases) / sizeof(cases[0]));
    return failed != 0;
}
