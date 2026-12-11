/* The program's own symbols (port/platform/image_symbols.c), looked up in this test's program: a global's start and
   inside it, a function's start, an address in no symbol, the name's hash (Linux; elsewhere it checks only that
   there are none) */
#include <stdio.h>
#include <string.h>

#include "port/image_symbols.h"
#include "port/xxh64.h"

int symbols_test_table[64] = {1}; /* (in .data, with a size) */

__attribute__((noinline)) int symbols_test_function(int x) {
    return x * 3 + symbols_test_table[x & 63];
}

static int failed;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("FAIL: %s\n", what);
        failed++;
    }
}

int main(void) {
#if defined(__linux__)
    const ImageSymbol *s = port_image_symbol_at((uintptr_t)&symbols_test_table[0]);
    const char *table_name = "symbols_test_table";
    const char *function_name = "symbols_test_function";
    uintptr_t low, high;

    check(s != NULL && s->start == (uintptr_t)symbols_test_table, "a global's start");
    check(s != NULL && s->name_hash == port_xxh64(table_name, strlen(table_name), 0), "its name's hash");
    check(s != NULL && strcmp(s->name, table_name) == 0, "its name");
    check(port_image_symbol_at((uintptr_t)&symbols_test_table[40]) == s, "inside it");
    /* (past the symbol's own size: with ASan it holds the global's redzone too) */
    check(s != NULL && s->size >= sizeof(symbols_test_table) && port_image_symbol_at(s->start + s->size) != s,
          "past its end");
    s = port_image_symbol_at((uintptr_t)symbols_test_function);
    check(s != NULL && s->start == (uintptr_t)symbols_test_function &&
              s->name_hash == port_xxh64(function_name, strlen(function_name), 0),
          "a function's start and name");
    check(port_image_symbol_at(16) == NULL, "an address in no symbol");
    check(port_image_symbol_span(&low, &high) && low <= (uintptr_t)symbols_test_function &&
              (uintptr_t)symbols_test_table < high,
          "the span covers both");
    printf("image_symbols: %d failed (%d)\n", failed, symbols_test_function(1));
#else
    check(port_image_symbol_at((uintptr_t)main) == NULL, "no symbols off Linux");
    printf("image_symbols: %d failed\n", failed);
#endif
    return failed != 0;
}
