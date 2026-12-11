/* The keyed generator's numbers (port/platform/rand_keyed.c): one key, one number; each part of the key changes it;
   the numbers in range and evenly spread (a chi-squared test over 64 bins, and each bit set about half the time) */
#include <stdio.h>

#include "port/rand_keyed.h"

#define BINS 64
#define DRAWS 640000

static int failed;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("FAIL: %s\n", what);
        failed++;
    }
}

int main(void) {
    int a = port_rand_keyed_value(7, 0x40086550u, 312, 0);
    long bins[BINS] = {0};
    long bits[31] = {0};
    double chi = 0.0;

    check(a == port_rand_keyed_value(7, 0x40086550u, 312, 0), "the same key gives the same number");
    check(a != port_rand_keyed_value(8, 0x40086550u, 312, 0), "the seed changes it");
    check(a != port_rand_keyed_value(7, 0x40086554u, 312, 0), "the site changes it");
    check(a != port_rand_keyed_value(7, 0x40086550u, 313, 0), "the game time changes it");
    check(a != port_rand_keyed_value(7, 0x40086550u, 312, 1), "the draw's count changes it");

    for (uint32_t i = 0; i < DRAWS; i++) {
        /* keys as a run makes them: a few sites, consecutive passes, a few draws each */
        int v = port_rand_keyed_value(1, 0x40000000u + (i % 5) * 0x40u, i / 20, (i / 5) % 4);

        check(v >= 0 && v <= 0x7FFFFFFF, "in rand()'s range");
        bins[(uint32_t)v / (0x80000000u / BINS)]++;
        for (int b = 0; b < 31; b++) {
            bits[b] += (v >> b) & 1;
        }
    }
    for (int i = 0; i < BINS; i++) {
        double expected = (double)DRAWS / BINS;
        double d = (double)bins[i] - expected;

        chi += d * d / expected;
    }
    /* 63 degrees of freedom: 99.9% of uniform samples fall under 103.4 */
    check(chi < 103.4, "evenly spread over 64 bins (chi-squared)");
    for (int b = 0; b < 31; b++) {
        double share = (double)bits[b] / DRAWS;

        check(share > 0.495 && share < 0.505, "each bit set about half the time");
    }
    printf("rand_keyed: chi-squared %.1f (63 df), %d failed\n", chi, failed);
    return failed != 0;
}
