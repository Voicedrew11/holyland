/* The keyed random generator (port/include/port/rand_keyed.h). The game's thread. */
#include <stdio.h>
#include <stdlib.h>

#include "port/game_pass.h"
#include "port/host.h"
#include "port/rand_keyed.h"
#include "port/xxh64.h"

/* the draws each site made at the current game time: open addressing on the site's EE address */
#define SITES 4096

typedef struct {
    uint32_t site; /* 0: free */
    uint32_t game_time;
    uint32_t draws;
} SiteCount;

static struct {
    int read;
    int on;
    uint64_t seed;
    SiteCount sites[SITES];
    int full_warned;
} keyed;

static void read_asked(void) {
    const char *seed = getenv("KF4_RAND_KEYED");

    keyed.read = 1;
    if (seed == NULL || *seed == '\0') {
        return;
    }
    keyed.on = 1;
    keyed.seed = strtoull(seed, NULL, 0);
    fprintf(stderr, "[rand] keyed generator on, seed %llu (tests only: not the PS2's numbers)\n",
            (unsigned long long)keyed.seed);
}

int port_rand_keyed_on(void) {
    if (!keyed.read) {
        read_asked();
    }
    return keyed.on;
}

int port_rand_keyed_value(uint64_t seed, uint32_t site, uint32_t game_time, uint32_t draw) {
    uint32_t key[4] = {site, game_time, draw, 0x6B657964u /* "keyd" */};

    return (int)(port_xxh64(key, sizeof(key), seed) >> 33);
}

/* this site's count of draws at `game_time`, counted up: the count before this draw */
static uint32_t next_draw(uint32_t site, uint32_t game_time) {
    uint32_t slot = (site * 2654435761u) % SITES;

    for (int probe = 0; probe < SITES; probe++, slot = (slot + 1) % SITES) {
        SiteCount *c = &keyed.sites[slot];

        if (c->site == 0) {
            c->site = site;
            c->game_time = game_time;
            c->draws = 1;
            return 0;
        }
        if (c->site == site) {
            if (c->game_time != game_time) {
                c->game_time = game_time;
                c->draws = 0;
            }
            return c->draws++;
        }
    }
    if (!keyed.full_warned) {
        fprintf(stderr, "[rand] more than %d sites draw: the rest share count 0\n", SITES);
        keyed.full_warned = 1;
    }
    return 0;
}

int port_rand_keyed_draw(const void *site) {
    EEWord word = 0;
    uint32_t game_time = port_game_pass();

    if (!ee_word_try(site, &word)) {
        word = 1; /* (a caller outside the program's image: not the game's) */
    }
    return port_rand_keyed_value(keyed.seed, word, game_time, next_draw(word, game_time));
}
