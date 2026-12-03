# macOS (Apple Silicon)

The game builds and runs natively on arm64 macOS (no Rosetta), on MoltenVK. Windows and Linux build exactly as
before: every change is behind `__APPLE__` / `__aarch64__` or `if(APPLE)`, checked below.

Status (2026-11-26, an M1 on macOS 27.2): all 57 unit tests pass; `tools/boot_test.py` passes; `tools/frame_test.py`
passes with the PC renderer and paraLLEl-GS, and the scene renderer's pictures are the same run after run; the game's
logs for every pad script in `tests/` are byte for byte those of an x86-64 build of the same code, in the developers'
build and the release preset's (LTO) alike; `tools/map_tour.py` loads and pictures all 64 maps; a scripted run in a
window draws and presents. Not yet tried by a player: a long play in a window (see "Not done").

## Building and playing

Xcode's command line tools and Homebrew:

```sh
xcode-select --install
brew install cmake ninja glslang sdl3 molten-vk python
git submodule update --init
git -C third_party/parallel-gs submodule update --init Granite
git -C third_party/parallel-gs/Granite submodule update --init third_party/volk third_party/khronos/vulkan-headers
cmake --preset macos-clang            # or macos-clang-release (LTO), as players' builds are
cmake --build out/macos-clang
out/macos-clang/kf4 --disc <image>
```

The game finds MoltenVK beside itself (`libMoltenVK.dylib`, as a packaged build would carry it) or Homebrew's
(`port/platform/vulkan_library_macos.c`). Its data folder is `~/Library/Application Support/Holyland` and the
launcher's builds go in `~/Library/Caches/Holyland/builds` (`port/platform/data_dir.c`'s macOS rows). Until
2026-12-03 it used Linux's `~/.local/share/holyland`: the first start moves that folder's files over (its builds to
Caches), as the darker-reality folders were moved.

## What macOS needs, and why

### The EE's float mode on ARM

The game's threads compute as the EE's FPU does: round toward zero, denormals flushed on the way in and out
(`port/include/port/platform.h`). On x86 that is MXCSR `0xFFC0` (RZ, FTZ, DAZ), which each fiber keeps as its own.
On arm64 it is FPCR `0x01C00000`: RMode 3 (toward zero) and FZ, which flushes denormal operands and results
alike, FTZ and DAZ together. In that rounding a result is tiny before rounding exactly when it is after, so where
x86 and ARM detect tininess (after and before rounding) differs nowhere here. `PORT_MXCSR_*` hold FPCR values on
arm64 (FPCR keeps no flags: those are FPSR's), and `port_host_float_begin/end` switch FPCR for host code
(printf, strtod), as they switch MXCSR on x86.

- `port/platform/fiber.c`: an AArch64 switch for arm64 macOS (Mach-O): x19..x30, d8..d15 and FPCR kept; x18 is
  Darwin's. A new fiber starts with the EE's FPCR in its frame.
- VU1 uses DAZ alone (denormal operands read as zero, results not flushed), which ARM has no mode for. Its code
  already had the way without (`VU_DAZ 0`, `port/platform/vu1_internal.h`): the operands are masked in software,
  which gives the same bits; the HLEs' fast paths that check MXCSR's flags are off there, so VU1 runs its exact
  paths.
- `game/automap.c`'s mode switch, and `tests/ripple_test.cpp` and `tests/vu1_record_test.cpp`, use FPCR or
  `fesetround` where they used MXCSR.

### Integer division

ARM's division never traps. INT_MIN / -1 gives INT_MIN and remainder 0, as the EE's DIV does (what
`port/platform/int_divide.c` makes of x86's trap). A division by zero gives 0, where ee-gcc's check stops the PS2 and
x86 traps: on arm64 macOS the compiler puts that check before each of the game's divisions
(`-fsanitize-trap=integer-divide-by-zero`, `KF4_GAME_FLAGS`), and `int_divide.c` reports its trap (`brk #0x5503`)
as x86's: "integer division by zero at ...: the PS2 stops at this division too".

### The program's image

- EE addresses for the program's globals come from its Mach-O segments (`port/platform/ee_address.c`), as from
  Linux's PT_LOADs; none of the port's address model depends on where the image is. A mod's plugin's segments too
  (`port_address_add_module`: its image found with `dladdr`).
- Mach-O wants `segment,section`: the decomp's few `__attribute__((section(".bss")))` (kept from its matching) are
  given Mach-O names in the staging copy at configure (CMakeLists.txt, Apple only): `.bss` and `.data` in `__DATA`,
  `.rodata` in `__DATA_CONST,__const` (its tables hold pointers, which a position-independent program relocates).
- arm64 macOS links every program position independent, with ASLR: save states (which need the program at a
  fixed address) are off there and say so (`port/platform/savestate.c`). Quick saves work. Save states could come
  back by starting the game again without ASLR (`posix_spawn`'s `_POSIX_SPAWN_DISABLE_ASLR`, which works for an
  unsigned or ad hoc signed program).
- `port/platform/kernel.c`'s `signal` (a semaphore's) is named `kernel_sema_signal` on macOS: macOS's `<stdlib.h>`
  declares the C library's.
- Thread names: `pthread_setname_np(name)`, macOS's form (`port/platform/thread_name.c`).

### Vulkan: MoltenVK

- Granite (the device) and SDL (the window's surface) must load the same Vulkan library, and look where macOS has
  none: `port/platform/vulkan_library_macos.c` gives both (`GRANITE_VULKAN_LIBRARY`, `SDL_VULKAN_LIBRARY`) the
  first of `libMoltenVK.dylib` or `libvulkan.1.dylib` beside the program, then Homebrew's loader, then its MoltenVK.
- The synchronization2 layer is not built: MoltenVK has `VK_KHR_synchronization2` itself (and the layer is an ELF
  one).
- Granite's timer: macOS has no `clock_nanosleep` (`cmake/granite_macos.cmake`, made with the other Granite edits;
  code for `__APPLE__` only).
- **The shaders.** MoltenVK's SPIR-V to Metal (SPIRV-Cross) turns `gl_SampleMaskIn` read in a function other than
  `main()` (`pcr_prim.h`'s `trace()`) into Metal that does not compile: the function takes an array, the call
  passes a number. With `PCR_MOLTENVK`, `main()` reads it into a global that `trace()` reads. macOS's build makes
  the renderers' shaders with that define, into its build folder (`tools/build_shaders.py --define PCR_MOLTENVK
  --pc-out --scene-out`, CMakeLists.txt), and takes them instead of the committed `pcr_shaders.h` and
  `scn_shaders.h` (`KF4_MACOS_SHADERS`). So a macOS build needs `glslangValidator`. Without the define the shaders
  compile to the same SPIR-V as before (checked with one glslang).
- MoltenVK warns "Metal does not support disabling primitive restart": harmless unless a draw's indices use the
  largest value for a vertex (none showed in the pictures).

### The launcher

`launcher/platform/macos.cpp`, from Linux's: processes, libcurl (`/usr/lib/libcurl.4.dylib`, opened at run time),
the system's file chooser (osascript). A release is `Holyland.app` in a zip (`packaging/macos/build-macos.sh`; GitHub's
`macos-15` runner makes it, `release.yml`'s macos job): the launcher, its SDL3 in `Frameworks`, and `content/` with the
source, CMake, Ninja, MoltenVK and SDL3. The player's compiler is Apple's Command Line Tools, which the launcher asks
for (`build_blocker`). The app is signed ad hoc, not notarized: the first open is refused, and allowed in System
Settings > Privacy & Security > Open Anyway. Unzipped by the player, every file is quarantined; the launcher clears
the shipped tools' quarantine before it runs them (macOS kills a quarantined program it was not asked to open, with a
dialog). The data folder is `~/Library/Application Support/Holyland`, the builds in `~/Library/Caches/Holyland/builds`
(an older `~/.local/share/holyland` is moved there at the first start). It updates itself (LAUNCHER.md, "Updates").

Checked on the M1 (2026-12-02): the zip unzipped as a browser leaves it (every file quarantined), the app allowed once,
the game built in 76 s with no Homebrew on `PATH` and played; `kf4` uses the shipped MoltenVK and SDL3. The update
from 0.0.1 to 0.0.2 (`packaging/macos/update_test.sh`) passed.

## How it was checked

- **The same game as on x86.** An x86-64 build of the same code (the address of everything as on Linux, run under
  Rosetta) and the arm64 build ran every pad script in `tests/` and `tests/motion/` with `boot_test.py`'s flags
  (`--fast --headless --clock ... --saves none --no-audio`): the logs (each vblank's events, the map, the player's
  place and heading, HP) are byte for byte the same, about 37,000 vblanks in all: New Game, walking, twin-stick,
  menus, casting, combat, a kill, the herb, a cinematic.
- **Pictures.** `frame_test.py --renderer pc` and `--renderer gs` pass (the same pictures every run, a dense stretch
  of the opening, a read-back leaving nothing behind). The scene renderer's pictures at the same vblanks are the same
  run after run, and show the title and the first map as they should.
- **Every map.** `tools/map_tour.py --renderer scene --positions 2`: all 64 maps load, 8 of 8 views each, no crash
  and no MoltenVK error. Its "unusual" notes (some views dying, flat or black where the made-up place has no floor or
  no light, a few players placed nearby) want comparing with a Linux tour (`tools/tour_compare.py`); the pictures
  looked at were right. With `--gsreplay out/macos-clang/kf4-gsreplay` (map_tour looks for it in the Linux and
  Windows build folders only) six maps' captures replayed through VU1 again with no packet different.
- **A window.** A scripted run (`--input tests/newgame.pad`, no `--headless`) made its swapchain on the game's device
  and presented to the end. Its speed was not judged: the screen was asleep through the night, and macOS holds back
  the pictures of a window no one can see (the run's `[stats]` show it waiting to present).
- **Windows and Linux unchanged.** Every changed C, C++ and shader file, resolved with `unifdef` as Linux and as
  Windows (x86-64) compile it, is the same text at the base commit and now, but `pcr_prim.h`, whose one change
  (`PCR_SAMPLE_MASK_IN`) compiles to the same SPIR-V; the committed SPIR-V headers are unchanged. Granite's
  `util/timer.cpp`, as edited, resolves the same for both. The CMake changes are inside `if(APPLE)` / `if(NOT APPLE)`;
  `tools/build_shaders.py` writes what it wrote without its new options. The new files
  (`port/platform/vulkan_library_macos.c`, `cmake/granite_macos.cmake`, `launcher/platform/macos.cpp`) are built on
  Apple only.

## Not done

- A long play in a window. A first one (2026-11-26, the M1, release preset, scene renderer, fullscreen 1680x1050 with
  FIFO): the sound and the pictures right, the setup, the settings and the hands saved, 30 to 60 pictures a second
  and never under 30, with a few hitches of 80-180 ms as the first start made its pipelines.
- Speed: measured on an M1 ("Speed on the Mac"); the next steps under "Next: speed on the Mac".
- The first start compiles every pipeline for Metal before play ("Building shaders": about 50 s on the M1 the first
  time, 2-10 s on later starts from the cache in the data folder and the system's Metal cache). A pipeline seed would
  not shorten it: `port/gs/pc/pipeline_seed.bin` lists the PC renderer's pipelines, the scene renderer lists its own
  (7,710), and the time is Metal compiling them. Shipping compiled Metal archives (tied to the GPU and the macOS
  version) is the only way to shorten it, and not worth it yet.
- Notarizing (an Apple Developer account), Intel Macs (an x86-64 or universal app; the game was run under Rosetta
  only for comparing), the mods site's links and update deltas (LAUNCHER.md, "Not done").
- Mods: plugins load (`dlopen`), but hooks are x86-64 only (`port/platform/mod_hooks.c` writes an x86 jump over the
  `-fpatchable-function-entry` pad, which only x86-64 builds get): on arm64 a hook is refused. An AArch64 jump
  (`ldr x16, #8; br x16` and the address: 16 bytes, the pad's size) would do, with `pthread_jit_write_protect_np` or
  the program's text made writable, as macOS's hardened code allows.

## Speed on the Mac (an M1, 2026-12-02)

Measured on an M1 (4+4 CPU cores, 7-core GPU, 8 GB, a 60 Hz screen) at the owner's settings (1920x896 inside, SMAA
T2x, native draw), map 0, in a window. Xcode's Metal System Trace (`xcrun xctrace record --template 'Metal System
Trace' --attach PID`) shows each Metal pass on the GPU; the game's own `KF4_GSN_GPU_TIME` cannot place time inside a
pass there (MoltenVK's timestamps on Apple GPUs are taken at pass boundaries only).

- **The CPU is not the bound**: the game's thread 20% busy, kf4-dma 30%, kf4-pc 18% (`sample`).
- **Placing the vertices was a third of the GPU's time** (`scn_place_*.comp`, 10 ms a picture): a workgroup a run, so
  the map's own mesh ran on one GPU core while the others waited. Runs are now split into workgroups of 64 vertices
  (`scn_draw.cpp`, `KF4_SCN_PLACE_SPLIT`): 2.5 ms a picture, the vblank's scene 21.2 to 13.6 ms, the pictures byte
  for byte the same. Smaller pieces were slower (32: 14.0, 16: 16.5).
- **The 30 a second was uneven**: the window's present at a vblank waited for its picture only where the vblank before
  had one, so at 30 every other frame (coming 3-4 ms after its vblank) was shown a vblank late, the frames 1 and 3
  vblanks apart. It now waits where a picture came at either of the last two vblanks (`video.c`,
  `KF4_PRESENT_WAIT_TWO`): every frame shown at its own vblank, 2 apart, the game's speed unchanged.
- **`precise` was a function call on the GPU**: SPIRV-Cross makes each `precise` operation of VU1's exact arithmetic
  (`port/render/shaders/vu1_*_maths.h`, `ripple_maths.h`) a call to a helper it marks never to be inlined
  (`spvFMul`, `spvFAdd`, `spvFSub`), found in an Xcode GPU capture's compiler remarks. On macOS each step is now kept
  exact by `VU_HIDE` instead (`vu_exact.h`: its bits XORed with a zero only the dispatch or draw knows, so that Metal's
  fast maths cannot fuse or reorder it): the vblank's scene 14.7 to 10.4 ms, the pictures between drawn on map 0 49
  to 1,052 in the same run; 21 pictures at seven places (water's included) byte for byte the same as with `precise`.
  Elsewhere `VU_PRECISE` is `precise` and the SPIR-V is byte for byte as before. Metal's fast maths off instead
  (`MVK_CONFIG_FAST_MATH_ENABLED=0`) was slower (15.1 ms a picture) and changed the fragment shaders' pictures.
- **The pixel shader's loop over records**: the scene renderer's pixel shader (`pcr_prim.h`, its records) runs its
  whole body once for each record in the simdgroup (`PCR_EACH_RECORD`, a loop round `subgroupBroadcastFirst`), so that
  AMD loads each field once. In Metal the loop round 7,645 instructions cost the shader its registers (180 values kept
  in copies across it, from the capture's compiler remarks) and the main pass ran 16% of the simdgroups it could. On
  macOS each pixel now reads its own record, without the loop (the table's index `nonuniformEXT`): fragment occupancy
  16 to 24%, the vblank's scene 10.4 to 8.0-8.3 ms, pictures between on map 0 1,052 to 1,250-1,330; the 21 pictures
  byte for byte the same, the other platforms' SPIR-V too. With `VU_HIDE` the placing's compute pass went 2.85 to 0.33
  ms.
- **The pictures between did not fit at 60** (before the changes above): one draws the whole scene again (14.6 ms of the M1's GPU, median), and the
  budget (`pcr_budget.h`) rightly left it out. Since pull pacing (`docs/plans/pull-pacing.md`, on by default) none is
  left out for its predicted cost: each is drawn when the GPU has room, so a slow GPU shows as many as it draws. The
  M1 numbers in this list were measured with the budget's admission (`KF4_SCN_PULL=0` now) and are owed again. Also tried: Metal argument buffers, anti-aliasing off, indirect draws
  off (none moved the scene's cost by more than half a millisecond); the vertex maths in the vertex shaders instead
  (`KF4_SCN_PLACED=0`: 29.7 ms, worse).

## Next: speed on the Mac

1. **The scene's GPU cost** (about 6-8 ms on the M1 since `VU_HIDE` and the records without the loop; 11-14 in the
   heaviest views). The main pass's pixel shader is the most of it (about 4 ms, 24% occupancy, 7,645 instructions),
   from an Xcode GPU capture: launch `kf4` from Xcode (Debug > Debug Executable, Metal API Validation off).
2. **Cheaper pictures between on slow GPUs**: drawn from the last picture (moved by the camera) rather than the whole
   scene again; the way to 60 and above on an M1 or a phone.
3. **120 Hz Macs (ProMotion)**: at the screen's rate above 60 the pictures are timed by the screen's refresh clock,
   which on macOS is fed by a CoreVideo display link (`port/platform/screen_vblank.c`, since 2026-12-03: on the M1's
   60 Hz panel it locks at 60.0001 Hz). Not tried on a 120 Hz screen yet. (`--frame-rate unlocked` is not broken, as
   an earlier note here said: its "frame rate 7672" in `--stats` is the candidates it asks for, by design, of which
   the renderer draws what it can; macOS offers no mailbox present mode, so on a 60 Hz screen it shows what Monitor
   does.)
4. **VU1's fast paths on arm64 (small).** VU1 spent 0.44 s of a 2,500-frame walk at the player's settings: worth it
   only if the CPU becomes the bound. `VU_DAZ` is 0 on arm64; FPSR's sticky flags could stand in for MXCSR's.
