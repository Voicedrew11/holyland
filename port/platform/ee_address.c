/* EE addresses for the PC: the 32-bit numbers EEWord holds (port/host.h).

   Below EE_RAM_SIZE an EE address is an offset into game RAM, as on the PS2. The game's own globals
   (its data, its read-only data and its code) live in the program's image, not in game RAM, so they
   get EE addresses too: each section of the program is given a window above EE_STATIC_BASE, in the
   order the host lists them, each in a 32 MB slot of its own and at the host's alignment (add_region); so do a mod's plugin's, when it is loaded (port_address_add_module: its buffers are the
   game's as the program's are). A pointer anywhere else (the stack, the C heap) has no EE address. */
#ifndef _WIN32
#define _GNU_SOURCE /* dl_iterate_phdr */
#endif
#include <stdint.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#else
#include <link.h>
#endif

#include "port/host.h"
#include "port/platform.h"

#define EE_STATIC_BASE 0x40000000u
#define EE_WINDOW_SLOT 0x2000000u /* 32 MB: each of the image's windows starts at a multiple of it */
#define MAX_REGIONS 96

typedef struct {
    uintptr_t start;
    uintptr_t end;
    uint32_t ee_base;
} Region;

static Region regions[MAX_REGIONS];
static int region_count;
static uint32_t next_ee_base = EE_STATIC_BASE;
/* the program's own windows each take a slot (EE_WINDOW_SLOT); a mod's plugin's, added later, are packed (64 KB) */
static uint32_t window_slot = EE_WINDOW_SLOT;

/* So that two builds of the same game hold the same numbers in its memory (docs/plans/delta-time.md V1):
   - the game's own globals (the save state's image: port/platform/state_begin.c, whose markers lie at 64 KB
     boundaries) get windows at fixed EE addresses, its data's from port_state_data_begin and its zeroed data's from
     port_state_bss_begin: a global's EE address is then its offset among the game's globals, whatever the rest of
     the program (more code, other segments) put before it;
   - every other window keeps the host address's place in its 64 KB (the game rounds EE addresses up, a buffer to
     64 bytes, and must find the alignment the host gave), and the program's own each start a 32 MB slot.
   No window covers the game's fixed windows or the scratchpad's addresses (looked up first). */
#define EE_GAME_DATA_BASE 0x5C000000u
#define EE_GAME_BSS_BASE 0x5E000000u
#define EE_RESERVED_END (EE_SCRATCHPAD_ADDRESS + 0x10000u) /* the fixed windows and the scratchpad, up to here */

static int overlaps_reserved(uint32_t ee_base, uintptr_t size) {
    return (uint64_t)ee_base + size > EE_GAME_DATA_BASE && ee_base < EE_RESERVED_END;
}

/* a window from `start` to `end`; at `fixed_base`, or at the next free place when it is 0 */
static void add_window(uintptr_t start, uintptr_t end, uint32_t fixed_base) {
    uint32_t ee_base;

    if (region_count == MAX_REGIONS || end <= start) {
        return;
    }
    ee_base = (fixed_base ? fixed_base : next_ee_base) + (uint32_t)(start & 0xFFFFu);
    if (!fixed_base && overlaps_reserved(ee_base, end - start)) {
        next_ee_base = EE_RESERVED_END;
        ee_base = next_ee_base + (uint32_t)(start & 0xFFFFu);
    }
    if ((uint64_t)ee_base + (end - start) > (fixed_base == EE_GAME_DATA_BASE ? EE_GAME_BSS_BASE
                                             : fixed_base == EE_GAME_BSS_BASE ? EE_SCRATCHPAD_ADDRESS
                                                                              : 0xFFFFFFFFu)) {
        PORT_FATAL("the program's image is too large to give it EE addresses");
    }
    regions[region_count].start = start;
    regions[region_count].end = end;
    regions[region_count].ee_base = ee_base;
    region_count++;
    if (!fixed_base) {
        uint64_t next = ((uint64_t)ee_base + (end - start) + window_slot - 1) & ~(uint64_t)(window_slot - 1);

        next_ee_base = next > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)next; /* (full: the next window is refused) */
    }
}

extern char port_state_data_begin[], port_state_bss_begin[];

/* a section or segment: the program's own split where the game's globals begin */
static void add_region(uintptr_t start, uintptr_t end) {
    const uintptr_t splits[2] = {(uintptr_t)port_state_data_begin, (uintptr_t)port_state_bss_begin};
    const uint32_t bases[2] = {EE_GAME_DATA_BASE, EE_GAME_BSS_BASE};
    uint32_t base = 0;

    if (window_slot == EE_WINDOW_SLOT) { /* (the program's own: a mod's plugin has no game globals) */
        for (int i = 0; i < 2; i++) {
            if (splits[i] == start) {
                base = bases[i];
            } else if (splits[i] > start && splits[i] < end) {
                add_window(start, splits[i], base);
                start = splits[i];
                base = bases[i];
            }
        }
    }
    add_window(start, end, base);
}

#ifdef _WIN32
static void find_sections(void) {
    unsigned char *image = (unsigned char *)GetModuleHandleA(NULL);
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)image;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(image + dos->e_lfanew);
    IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(nt);
    int i;

    for (i = 0; i < nt->FileHeader.NumberOfSections; i++, section++) {
        uintptr_t start = (uintptr_t)image + section->VirtualAddress;
        uintptr_t size = section->Misc.VirtualSize;

        add_region(start, start + size);
    }
}
#elif defined(__APPLE__)
/* macOS: an image's segments, from its Mach-O header, as Linux lists its PT_LOADs; not __PAGEZERO (4 GiB of
   nothing) nor __LINKEDIT (the loader's tables). The header is the start of __TEXT, so the slide (ASLR's) is where
   the header is less where __TEXT asked to be. */
static void add_image_segments(const struct mach_header_64 *mh) {
    const struct load_command *lc = (const struct load_command *)(mh + 1);
    intptr_t slide = 0;
    uint32_t i;

    for (i = 0; i < mh->ncmds; i++, lc = (const struct load_command *)((const char *)lc + lc->cmdsize)) {
        const struct segment_command_64 *seg = (const struct segment_command_64 *)lc;

        if (lc->cmd == LC_SEGMENT_64 && strcmp(seg->segname, "__TEXT") == 0) {
            slide = (intptr_t)((uintptr_t)mh - (uintptr_t)seg->vmaddr);
        }
    }
    lc = (const struct load_command *)(mh + 1);
    for (i = 0; i < mh->ncmds; i++, lc = (const struct load_command *)((const char *)lc + lc->cmdsize)) {
        const struct segment_command_64 *seg = (const struct segment_command_64 *)lc;

        if (lc->cmd != LC_SEGMENT_64 || seg->vmsize == 0 || strcmp(seg->segname, "__PAGEZERO") == 0 ||
            strcmp(seg->segname, "__LINKEDIT") == 0) {
            continue;
        }
        add_region((uintptr_t)(seg->vmaddr + slide), (uintptr_t)(seg->vmaddr + slide + seg->vmsize));
    }
}

static void find_sections(void) {
    extern const struct mach_header_64 _mh_execute_header;

    add_image_segments(&_mh_execute_header);
}
#else
static int add_program_segments(struct dl_phdr_info *info, size_t size, void *data) {
    int i;

    (void)size;
    (void)data;
    /* the first object listed is the program itself */
    for (i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];

        if (ph->p_type == PT_LOAD) {
            uintptr_t start = info->dlpi_addr + ph->p_vaddr;

            add_region(start, start + ph->p_memsz);
        }
    }
    return 1;
}

static void find_sections(void) {
    dl_iterate_phdr(add_program_segments, NULL);
}
#endif

/* ---- A plugin's sections (port/platform/mod_api.c) ---- */
#ifdef _WIN32
void port_address_add_module(const void *inside) {
    HMODULE module = NULL;
    unsigned char *image;
    IMAGE_NT_HEADERS *nt;
    IMAGE_SECTION_HEADER *section;
    int i;

    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            (LPCWSTR)inside, &module)) {
        return;
    }
    image = (unsigned char *)module;
    nt = (IMAGE_NT_HEADERS *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    section = IMAGE_FIRST_SECTION(nt);
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++, section++) {
        uintptr_t start = (uintptr_t)image + section->VirtualAddress;

        add_region(start, start + section->Misc.VirtualSize);
    }
}
#elif defined(__APPLE__)
void port_address_add_module(const void *inside) {
    Dl_info info;

    if (dladdr(inside, &info) && info.dli_fbase != NULL) {
        add_image_segments((const struct mach_header_64 *)info.dli_fbase);
    }
}
#else
static int add_module_segments(struct dl_phdr_info *info, size_t size, void *data) {
    uintptr_t inside = (uintptr_t)data;
    int i, mine = 0;

    (void)size;
    for (i = 0; i < info->dlpi_phnum; i++) { /* (the object that holds the address) */
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
        uintptr_t start = info->dlpi_addr + ph->p_vaddr;

        if (ph->p_type == PT_LOAD && inside >= start && inside < start + ph->p_memsz) {
            mine = 1;
        }
    }
    if (!mine) {
        return 0;
    }
    for (i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];

        if (ph->p_type == PT_LOAD) {
            uintptr_t start = info->dlpi_addr + ph->p_vaddr;

            add_region(start, start + ph->p_memsz);
        }
    }
    return 1;
}

void port_address_add_module(const void *inside) {
    dl_iterate_phdr(add_module_segments, (void *)inside);
}
#endif

void port_address_init(void) {
    region_count = 0;
    next_ee_base = EE_STATIC_BASE;
    window_slot = EE_WINDOW_SLOT;
    find_sections();
    window_slot = 0x10000u;
}

int ee_static_window(int index, uintptr_t *start, uintptr_t *end, uint32_t *ee_base) {
    if (index < 0 || index >= region_count) {
        return 0;
    }
    *start = regions[index].start;
    *end = regions[index].end;
    *ee_base = regions[index].ee_base;
    return 1;
}

int ee_word_try(const void *ptr, EEWord *word) {
    const unsigned char *p = ptr;
    uintptr_t address = (uintptr_t)ptr;
    int i;

    if (p == NULL) {
        *word = 0;
        return 1;
    }
    if (p >= ee_ram && p < ee_ram + EE_RAM_SIZE) {
        *word = (EEWord)(p - ee_ram);
        return 1;
    }
    if (p >= ee_scratchpad && p < ee_scratchpad + sizeof(ee_scratchpad)) {
        *word = EE_SCRATCHPAD_ADDRESS + (EEWord)(p - ee_scratchpad);
        return 1;
    }
    for (i = 0; i < region_count; i++) {
        if (address >= regions[i].start && address < regions[i].end) {
            *word = regions[i].ee_base + (uint32_t)(address - regions[i].start);
            return 1;
        }
    }
    return 0;
}

EEWord ee_word_of(const void *ptr, const char *file, int line) {
    EEWord word;

    if (ee_word_try(ptr, &word)) {
        return word;
    }
    port_fatal(file, line, "pointer %p is neither in game RAM nor in the program, so it has no EE address", ptr);
}

void *ee_static_ptr_try(EEWord word) {
    static int last; /* (the game's thread; another thread's guess is only a slower look-up) */
    int i;

    /* the scratchpad keeps its PS2 address, so DMA tags and registers can name it as on the PS2 */
    if (word - EE_SCRATCHPAD_ADDRESS < sizeof(ee_scratchpad)) {
        return ee_scratchpad + (word - EE_SCRATCHPAD_ADDRESS);
    }

    /* collision and drawing look up the same section (the scratchpad's) again and again */
    if (word >= regions[last].ee_base && word - regions[last].ee_base < regions[last].end - regions[last].start) {
        return (void *)(regions[last].start + (word - regions[last].ee_base));
    }
    for (i = 0; i < region_count; i++) {
        if (word >= regions[i].ee_base && word - regions[i].ee_base < regions[i].end - regions[i].start) {
            last = i;
            return (void *)(regions[i].start + (word - regions[i].ee_base));
        }
    }
    return NULL;
}

void *ee_static_ptr_of(EEWord word) {
    void *pointer = ee_static_ptr_try(word);

    if (pointer == NULL) {
        PORT_FATAL("EE address 0x%08X is not one the PC handed out", word);
    }
    return pointer;
}
