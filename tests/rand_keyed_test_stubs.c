/* What port/platform/rand_keyed.c needs of the port, for its test: the test calls only its pure part */
#include <stdint.h>

#include "port/game_pass.h"
#include "port/host.h"

uint32_t port_game_pass(void) {
    return 0;
}

int ee_word_try(const void *ptr, EEWord *word) {
    (void)ptr;
    *word = 0;
    return 0;
}
