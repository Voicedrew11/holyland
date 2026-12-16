/* XXH64 (port/include/port/xxh64.h): the reference algorithm, written plainly */
#include "port/xxh64.h"
#include "port/sanitize.h"

#define P1 0x9E3779B185EBCA87ull
#define P2 0xC2B2AE3D27D4EB4Full
#define P3 0x165667B19E3779F9ull
#define P4 0x85EBCA77C2B2AE63ull
#define P5 0x27D4EB2F165667C5ull

static uint64_t rotl(uint64_t x, int r) {
    return (x << r) | (x >> (64 - r));
}

/* (no ASan: the state hash reads the globals' image, redzones between them and all) */
static PORT_NO_ASAN uint64_t read64(const unsigned char *p) {
    uint64_t v;

    port_raw_copy(&v, p, 8);
    return v;
}

static PORT_NO_ASAN uint32_t read32(const unsigned char *p) {
    uint32_t v;

    port_raw_copy(&v, p, 4);
    return v;
}

static uint64_t round64(uint64_t acc, uint64_t input) {
    acc += input * P2;
    return rotl(acc, 31) * P1;
}

static uint64_t merge64(uint64_t acc, uint64_t value) {
    acc ^= round64(0, value);
    return acc * P1 + P4;
}

PORT_NO_ASAN uint64_t port_xxh64(const void *data, size_t size, uint64_t seed) {
    const unsigned char *p = data;
    const unsigned char *end = p + size;
    uint64_t h;

    if (size >= 32) {
        uint64_t v1 = seed + P1 + P2, v2 = seed + P2, v3 = seed, v4 = seed - P1;

        for (; p + 32 <= end; p += 32) {
            v1 = round64(v1, read64(p));
            v2 = round64(v2, read64(p + 8));
            v3 = round64(v3, read64(p + 16));
            v4 = round64(v4, read64(p + 24));
        }
        h = rotl(v1, 1) + rotl(v2, 7) + rotl(v3, 12) + rotl(v4, 18);
        h = merge64(h, v1);
        h = merge64(h, v2);
        h = merge64(h, v3);
        h = merge64(h, v4);
    } else {
        h = seed + P5;
    }
    h += (uint64_t)size;
    for (; p + 8 <= end; p += 8) {
        h ^= round64(0, read64(p));
        h = rotl(h, 27) * P1 + P4;
    }
    if (p + 4 <= end) {
        h ^= (uint64_t)read32(p) * P1;
        h = rotl(h, 23) * P2 + P3;
        p += 4;
    }
    for (; p < end; p++) {
        h ^= (uint64_t)*p * P5;
        h = rotl(h, 11) * P1;
    }
    h ^= h >> 33;
    h *= P2;
    h ^= h >> 29;
    h *= P3;
    h ^= h >> 32;
    return h;
}

