/* The program's own symbols, from its ELF symbol table (port/include/port/image_symbols.h). */
#if !defined(_WIN32) && !defined(__APPLE__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* dl_iterate_phdr */
#endif
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port/image_symbols.h"
#include "port/xxh64.h"

#if defined(__linux__)
#include <elf.h>
#include <link.h>
#endif

static pthread_once_t once = PTHREAD_ONCE_INIT;
static ImageSymbol *symbols;
static size_t symbol_count;

#if defined(__linux__)

typedef struct {
    ImageSymbol symbol;
    const char *name; /* (while sorting: of several at one start, the first name) */
} Named;

static unsigned char *symbol_file; /* the program's file, kept: the symbols' names point into it */

static int by_start_then_name(const void *a, const void *b) {
    const Named *x = a, *y = b;

    if (x->symbol.start != y->symbol.start) {
        return x->symbol.start < y->symbol.start ? -1 : 1;
    }
    return strcmp(x->name, y->name);
}

static int main_program_bias(struct dl_phdr_info *info, size_t size, void *data) {
    (void)size;
    *(uintptr_t *)data = (uintptr_t)info->dlpi_addr;
    return 1; /* the first object is the program itself */
}

static unsigned char *read_whole(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    unsigned char *data = NULL;
    long length;

    if (f == NULL) {
        return NULL;
    }
    length = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    if (length > 0 && fseek(f, 0, SEEK_SET) == 0) {
        data = malloc((size_t)length);
        if (data != NULL && fread(data, 1, (size_t)length, f) != (size_t)length) {
            free(data);
            data = NULL;
        }
        *size = (size_t)length;
    }
    fclose(f);
    return data;
}

/* every function and object of the symbol table, at its place in this run */
static void read_symbols(void) {
    size_t file_size = 0;
    unsigned char *file = read_whole("/proc/self/exe", &file_size);
    const Elf64_Ehdr *header = (const Elf64_Ehdr *)file;
    const Elf64_Shdr *sections;
    uintptr_t bias = 0;
    Named *named = NULL;
    size_t count = 0;

    if (file == NULL || file_size < sizeof(*header) || memcmp(header->e_ident, ELFMAG, SELFMAG) != 0 ||
        header->e_ident[EI_CLASS] != ELFCLASS64 || header->e_shentsize != sizeof(Elf64_Shdr) ||
        header->e_shoff > file_size || (size_t)header->e_shnum * sizeof(Elf64_Shdr) > file_size - header->e_shoff) {
        free(file);
        return;
    }
    dl_iterate_phdr(main_program_bias, &bias);
    sections = (const Elf64_Shdr *)(file + header->e_shoff);
    for (int i = 0; i < header->e_shnum && named == NULL; i++) {
        const Elf64_Shdr *table = &sections[i];
        const Elf64_Shdr *strings;
        const Elf64_Sym *entries;
        size_t entry_count;

        if (table->sh_type != SHT_SYMTAB || table->sh_link >= header->e_shnum || table->sh_offset > file_size ||
            table->sh_size > file_size - table->sh_offset || table->sh_entsize != sizeof(Elf64_Sym)) {
            continue;
        }
        strings = &sections[table->sh_link];
        if (strings->sh_offset > file_size || strings->sh_size > file_size - strings->sh_offset) {
            continue;
        }
        entries = (const Elf64_Sym *)(file + table->sh_offset);
        entry_count = table->sh_size / sizeof(Elf64_Sym);
        named = malloc(entry_count * sizeof(*named));
        if (named == NULL) {
            break;
        }
        for (size_t k = 0; k < entry_count; k++) {
            const Elf64_Sym *e = &entries[k];
            int type = ELF64_ST_TYPE(e->st_info);
            const char *name;

            if ((type != STT_FUNC && type != STT_OBJECT) || e->st_value == 0 || e->st_shndx == SHN_UNDEF ||
                e->st_shndx >= SHN_LORESERVE /* (absolute and common: not a place in the image) */ ||
                e->st_shndx >= header->e_shnum || !(sections[e->st_shndx].sh_flags & SHF_ALLOC) /* (not loaded) */ ||
                e->st_name >= strings->sh_size) {
                continue;
            }
            name = (const char *)(file + strings->sh_offset + e->st_name);
            if (memchr(name, 0, strings->sh_size - e->st_name) == NULL || name[0] == 0) {
                continue;
            }
            named[count].symbol.start = (uintptr_t)e->st_value + bias;
            named[count].symbol.size = (size_t)e->st_size;
            named[count].symbol.name_hash = port_xxh64(name, strlen(name), 0);
            named[count].symbol.name = name;
            named[count].name = name;
            count++;
        }
    }
    if (named != NULL && count > 0) {
        qsort(named, count, sizeof(*named), by_start_then_name);
        symbols = malloc(count * sizeof(*symbols));
        if (symbols != NULL) {
            size_t kept = 0;

            for (size_t k = 0; k < count; k++) {
                if (kept > 0 && symbols[kept - 1].start == named[k].symbol.start) {
                    if (named[k].symbol.size > symbols[kept - 1].size) {
                        symbols[kept - 1].size = named[k].symbol.size; /* (its name stays the first's) */
                    }
                    continue;
                }
                symbols[kept++] = named[k].symbol;
            }
            symbol_count = kept;
        }
    }
    free(named);
    if (symbol_count > 0) {
        symbol_file = file;
    } else {
        free(file);
    }
}

#else

static void read_symbols(void) {
}

#endif

static void load(void) {
    read_symbols();
}

const ImageSymbol *port_image_symbol_at(uintptr_t address) {
    size_t low = 0, high;

    pthread_once(&once, load);
    high = symbol_count;
    while (low < high) { /* the last symbol starting at or before `address` */
        size_t mid = low + (high - low) / 2;

        if (symbols[mid].start <= address) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    if (low == 0) {
        return NULL;
    }
    {
        const ImageSymbol *s = &symbols[low - 1];

        if (address == s->start || address - s->start < s->size) {
            return s;
        }
    }
    return NULL;
}

int port_image_symbol_span(uintptr_t *low, uintptr_t *high) {
    pthread_once(&once, load);
    if (symbol_count == 0) {
        return 0;
    }
    *low = symbols[0].start;
    *high = symbols[symbol_count - 1].start + (symbols[symbol_count - 1].size ? symbols[symbol_count - 1].size : 1);
    return 1;
}
