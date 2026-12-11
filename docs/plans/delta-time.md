# Delta time: the game at the screen's rate

Plan, 2026-12-11. Nothing here is built yet.

The goal: every system of King's Field IV advances by the real time each displayed picture covers, at any rate (30
to 500 a second, VRR included). Movement, timers, AI, randomness, hits, effects, scripts and menus alike. No fixed
tick under the game: one game update per picture, with that picture's `dt`. Every picture is a real game frame, so
the renderer's pictures between frames go away.

What must hold:

- **Parity**: the game plays as the PS2's does. Speeds, distances, durations, reaction times, attack timings, damage,
  and the odds of every random choice the same in seconds and units, within the tolerances of section 3.
- **A reference mode that is the PS2's game bit for bit**: with `dt` exactly 1/30 s every update, the converted game
  must be today's game exactly. Every existing test keeps proving what it proves today, and every conversion is
  checked against it.
- **Determinism**: the same inputs and the same list of `dt` give the same game, on every run and platform.
- **No bug left by a missed site**: every place the game counts frames is listed, converted and tested (the ledger,
  V0).

The setting stays "Original" (today's game) until stage 9's sign-off.

## 1. Where we start

From the decomp (406 game files, 176,530 lines of C):

- **One main loop.** `GameLoop_Run` (`decomp/src/game/core/game_loop.c`) calls about 30 updates in a fixed order each
  pass: `Input_Update`, `Script_UpdateAll`, `Player_Update`, `GameLoop_UpdateCameraShake`, `Interact_FindTarget`,
  `MapLoad_Update`, `Player_UpdateArmModels`, `MapObject_UpdateAll`, `Entity_UpdatePool`, `Entity_UpdateAll`,
  `MapItem_UpdateFalling`, `Gold_Update`, `Player_UseItem`, `Player_UpdateWeaponAim`, `Effect_UpdateAll`,
  `LinkedPoint_UpdateFollows`, `Hud_Update`, `Sound_Update`, `Game_StepFade`, `Splash_Update`, `ItemEffect_Update`,
  `GameLoop_UpdateCamera`, `WeaponTrail_Update`, `GameLoop_DrawFrame`, `MapItem_UpdatePickup`, the menus and pause.
- **30 passes a second**, paced by `Display_SwapBuffers` (`core/display.c`) waiting for the odd field's vsync.
- **No time variable anywhere.** Every speed is a distance per pass, every timer counts passes
  (`player_state.position.y += player_state.fall_speed` in `player/player_collision.c`, for one).
- **The census** (rough patterns; `tools/dt_census.py` in stage 0 replaces it with a complete list):

  | Pattern | Lines |
  |---|---|
  | counters stepped by one (`timer++`, `->frame--`) | 1,283 |
  | timer or frame fields compared to a number | 740 |
  | small whole steps (`+= 1`, `-= 30`) | 391 |
  | movement steps (`+= speed`, `velocity`, `gravity`) | 330 |
  | `rand()` calls | 505 |
  | `frame_counter` uses (87 files), of them "every Nth pass" checks (`frame_counter & 3`) | 307, 118 |

  By folder: enemies 1,444 (78 files, each enemy's behaviour written by hand), menus 343, effects 300, save 249 (mostly
  loops, not frame-tied), player 191, entities 145, core 119, models 110, the rest under 100.
- **The compiler's census** (`tools/dt_census.py`, 2026-12-11; the ledger `docs/plans/delta-time-ledger.tsv`): 5,730
  sites in the 206 files the build compiles, each with a proposed kind, all still to be reviewed. By what the compiler
  found: 2,208 steps (`++`, `+=` on memory that outlives the function), 1,934 timer comparisons, 286 self-updates,
  55 scalings, 431 `rand()`, 221 `frame_counter` uses, and 595 lines only the patterns above catch (to be looked at).
  By how the play loop reaches them: 1,043 by calls from `GameLoop_Run`, 4,177 through the tables of handlers (the
  creatures', the effects'), 47 through an address taken, 56 outside the loop (boot, title, handlers stored by code
  the loop does not reach), 407 in code nothing refers to (debug, `DarkKnight_GuardThenMeleeAttack`, and
  `GameClock_Tick`, which this build never calls).
- **Outside the C**: the disc's scripts wait in passes (the script interpreter, `script/script.c`); motion data is keyed
  per pass (`model/model_motion.c`, `model/motion.c`).

## 2. Design

### 2.1 Time

- **`dt` in whole sub-ticks.** A PS2 pass (1/30 s) is 256 sub-ticks; each update's `dt` is a whole number of them,
  measured from the presentation and rounded. The game reads it as `t = dt / 256.0f`, passes as a float, exact in
  binary floating point. The same list of `dt` then always gives the same floats, and a run replays exactly from its
  inputs and its list (2.9). At `dt = 256`, `t` is exactly 1.0: the reference mode.
- **Durations in the game's own unit.** Every timer, period, wait and threshold stays a count of passes as the game's
  data and code write it (a wind-up of 20, a script wait of 60), now read as a float of game time: 20 passes is 2/3 s at
  every rate. Nothing is rewritten in seconds: the data stays the disc's.
- **The longest step.** `dt` is at most 256 (one pass). A picture that took longer is split into several updates of
  at most a pass each, so collision never takes a step longer than the PS2's. This is the game's only fixed rule about
  time, and it applies only below 30 pictures a second.

### 2.2 The kinds of site, and what each becomes

Every frame-tied site in the ledger (V0) is one of these. Each conversion goes through a helper (2.3), never
hand-written maths.

| Kind | The PS2's form | With dt |
|---|---|---|
| **Motion** | `x += v` | `x += v * t` |
| **Accelerated motion** (falls, jumps, thrown things) | `v += a; x += v` | `gt_fall`: `x += v*t + a*t*(t+1)/2; v += a*t`, on the PS2's positions at whole passes |
| **Decay** | `v *= f` | `v *= powf(f, t)` |
| **Approach** | `x += (target - x) * k` | `x += (target - x) * (1 - powf(1 - k, t))` |
| **Turning** | `a += rate`, wrapped | `a += rate * t`, wrapped |
| **Timer** (count down or up, act at a value) | `if (--timer == 0) act();` | `timer -= t; if (timer <= 0) act();` with the overshoot kept where the timer repeats (`timer += period`), so a repeating timer never drifts |
| **Periodic check** (`frame_counter & 3`) | every Nth pass | a timer of N passes per check site, phase kept from the game clock (2.4) |
| **Chance per pass** (`if (rand() % 100 < p)` each pass while a condition holds) | a geometric wait | the wait drawn once when the condition starts (2.5), the act when game time reaches it |
| **Chance per event** (one `rand()` when something happens: an attack choice, damage spread, a drop) | one draw | unchanged: one draw per event at any rate |
| **Threshold on a moving value** (a door's angle reaches its stop, a fall passes a height) | checked each pass | checked each update; the value clamped at the threshold, the act at the crossing |
| **Animation playback** | a frame of motion data a pass | playback position a float of passes; bones blended between the keyframes about it (positions, rotations by nlerp); events keyed to a motion frame fire as the position crosses that frame |
| **Hits** | weapon and target volumes tested at each pass | swept: the weapon's and each projectile's volume from its last update's place to this update's tested against each target, so a hit does not depend on the rate. A hit is a hit (5.1): the player's and the enemies' alike; the game's own rules on how often a swing may hit stay; a sweep stops at the first wall it meets |
| **Per-event, not per-pass** (a counter of kills, a loop over slots) | | not frame-tied: no change, with the reason in the ledger |

### 2.3 The helpers

`port/include/port/game_time.h` with `game/game_time.c`, written and unit-tested before any conversion. Every helper
is exact at `t == 1.0`: there it computes the PS2's own expression, bit for bit (by the same operations, or by taking
the PS2's expression when `t == 1.0` where the general form rounds differently, as `gt_approach` does). So reference
mode is today's game exactly, whatever is converted.

Rules, checked by review and by `tools/dt_lint.py` (stage 0):

- converted code has no per-pass arithmetic on a ledger site except through the helpers;
- no clock is read in game code: `dt` comes only from the port's pacing (or a replay's list);
- no `rand()` in a per-pass branch: every draw is a chance per event or a drawn wait (2.5).

### 2.4 Clocks and phases

- `frame_counter` becomes game time in passes (a float; its whole part is what the game's code reads as the count).
  The 118 "every Nth pass" checks become per-site timers; where several sites use the same phase (things meant to run
  on alternate passes to share the work), each keeps its own timer, so the phase no longer matters.
- The play time is read from the PC's clock (the drive's clock, `core/play_time.c`): it stays real time. Every check
  fixes the clock (`--clock`), the one thing that differed between two otherwise identical runs in stage 0.
  (`core/game_clock.c`'s `GameClock_Tick`, a vblank handler on the PS2, is never called in this build: nothing to do.)

### 2.5 Randomness

The PS2's generator (`rand()`, 505 calls) stays, and so do its odds. What changes is **when** it is drawn:

- **Chance per event**: one draw when the event happens, as now. The number of draws does not depend on the rate.
- **Chance per pass while something holds** (an enemy deciding each pass whether to attack, a flicker): the PS2's game
  draws once a pass, so at another rate the number of draws would change, and the odds with it. Instead, when the
  condition starts, the wait is drawn once from the same geometric distribution the PS2's per-pass draws make
  (`gt_wait_chance(p)`: the passes until the first success of a chance `p` per pass), and the act happens when game
  time reaches it. Same odds in time, one draw, at any rate.
- **Reference mode** keeps the PS2's per-pass draws exactly (the helper draws per pass when `t == 1.0`), so it stays
  bit for bit. In live mode the sequence of draws differs from the PS2's, so random outcomes are compared by their
  distributions (V4), not one by one.
- So that rate invariance can still be tested exactly (V3), the generator can be switched (tests only,
  `KF4_RAND_KEYED`) to one keyed by the draw's site (its caller's address), the **whole pass** of game time it is drawn
  in, and how many draws that site made before in that pass (which stands for the creature's slot: a loop over the
  creatures draws for each in turn). The pass, not the exact game time: at another rate the same decision lands on
  whichever update crosses its moment, a little earlier or later, and keyed by the exact time it would get another
  number and the runs would part. A decision whose moment falls on a pass boundary can still land in two different
  passes at two rates; the event log shows it as a moved event (V3), and the memory diff as the outcome that differs.

### 2.6 Layouts and saves

- **The game's structs keep their layouts** (EE addresses, the save image and mods depend on them). Where a counter
  of passes needs a fraction, the whole part stays in the game's field and the fraction goes in a port-side table
  beside it, indexed by the entity's or object's slot (`port/platform/game_time_frac.c`). The ledger names each one.
- **Game saves and quick saves** store the whole parts, as the PS2's; the fractions are not saved (at most a pass of
  difference on load). Old saves load, new saves load in older builds.
- **Save states** add the fractions and the step list (build-tied already).
- **No new state among the game's globals.** Whatever the conversion adds (the fractions above, the per-site timers of
  the 118 periodic checks, a helper's own state) lives in port-side tables, never in a global or static of the game's
  code (`patches/`). Not only for saves: the game's globals keep the same EE addresses in every build only while they
  are the same globals (port/platform/ee_address.c gives them fixed windows, from 64 KB-aligned markers), and a global
  added among them moves every one after it, so that a converted build could no longer be compared with today's word
  for word (V1). `tools/dt_lint.py` checks it (a new rule, stage 1).

### 2.7 Input

Read every update. Sticks move the player at once. Button presses are seen once each, on the update after the press
(an edge per update), whatever the rate. The pad's repeat timers (menus) are timers like any other.

### 2.8 Pacing and the renderer

- **Reference mode**: today's loop, untouched.
- **Live mode**: one game update per presented picture. `Display_SwapBuffers`' vsync wait becomes the port's present;
  `dt` is the time from the last picture's present to this one's, rounded to sub-ticks. The PS2's 60 Hz vblank stays
  for what runs below the game (the IOP sound side, timers, the disc) on the port's own clock, as now.
- **Pictures between frames are not drawn in live mode.** Reference mode keeps them until stage 8, where the owner
  decides whether they are removed (about 5,500 lines of their own, hundreds more through the renderer).

### 2.9 Replays and bug reports

Pad scripts and recorded input move from vblank numbers to game time, with the list of `dt` when recorded in live
mode; old scripts are reference-mode scripts. The F1 "Report an Issue" file and the crash report carry the timing mode
and the last seconds of inputs and steps, so a live-mode report replays exactly here.

### 2.10 Mods

- The game interface ID (`modding/game_interface.txt`) changes when converted functions' signatures do: mods are
  rebuilt.
- The mod API gains `hl_game_dt()`; `docs/port/MODDING.md` says every update is a picture, and that per-pass counting
  in a mod must use the helpers. The example mods are converted.

## 3. Validation

Each check runs on every patch to `patches/` once its stage is reached (CI for the headless ones; the real-window ones
on the owner's machine). No stage is done until its checks pass.

### V0. The ledger: every site listed, converted, tested

`tools/dt_census.py` writes `docs/plans/delta-time-ledger.tsv`, a row a site:
`file, function, line, the code, kind (2.2), helper, status, the scenario that runs it`.

- **Found two ways**: the patterns of section 1, and a compiler pass (libclang over the decomp's C) listing every
  write to memory that is not a local (globals, fields through pointers) and every `rand()` in every function reachable
  from `GameLoop_Run`'s updates, by the call graph. Each list is checked against the other.
- **No site without a kind**; "not frame-tied" needs a reason. A patch that touches a function updates its rows (CI
  compares the ledger's functions with the patches').
- **Every row names a scenario that executes it** (V4's coverage).

### V1. Reference parity: bit for bit

With `dt` 256 every update, the converted game must be today's exactly, over every pad script in `tests/`, the 50
scenarios (`tools/scene_scenarios.py`), `tools/boot_test.py`, `tools/frame_test.py`, `tools/state_test.py`
(`tools/dt_compare_builds.py`, today's build as A, the converted one as B):

- **the event log** the same at every pass (`KF4_EVENT_LOG`, functions by name: the same in any build);
- **the game's memory** the same, word for word, at passes every 300 and at the end (`tools/dt_ramdiff.py --exe-b`):
  a word that differs only because it points at the same function or global, moved by the rebuild, is equal; nothing
  else may differ;
- pictures byte for byte today's (`--dump-frames`, `tools/map_tour.py`).

Not the per-pass state hash: it compares two runs of **one** build. A converted build moves the functions after each
changed one, and the game keeps pointers to functions (handlers, actions), so its memory differs as numbers while it
is the same as state. Stage 0 tried a hash that counts every pointer as the symbol it points at; it cannot tell a
pointer from a number for certain (the game packs pairs of 16-bit values that fall in the program's address range),
so the exact comparison, which looks only at the words that differ, is the check. Stage 0 also made two builds'
memory comparable at all: the game rounds addresses in its buffers up (64 bytes and more), and the EE addresses the
PC gave its globals moved with each build, so the same play loaded data at different places in its load buffer;
now the game's globals have fixed EE windows (port/platform/ee_address.c) and the load buffer a fixed alignment.
Checked: the normal build and the coverage build (different code, different layout) give the same events and the
same memory at passes 1, 300, 600 and 900 of a new game; a clock an hour apart shows as the one word it changes.
The suite (`tools/dt_suite.py`, 55 runs: the pad scripts and `layer_inventory.py`'s scenarios) repeats exactly on one
build, events and the state hash at every pass, and gives the same events in the build before the fixed windows and
the one after. Three kinds of run never repeat and are left out: the cinematic camera and the developers' mouse spin
(`KF4_DIAG_SPIN`), which step by the wall clock, and anything without `--clock`.

Every conversion, however small, passes V1 before anything else.

### V2. Determinism

- The same inputs and the same list of `dt` give the same state hashes twice on one machine (one build), and the same
  event logs on Linux, Windows and macOS ARM (CI; their memory compared once `tools/dt_ramdiff.py` reads PE and
  Mach-O symbols too: it reads ELF only).
- Game code's float flags pinned (no fast-math, `-ffp-contract=off`, the PS2-exact maths library), checked by CI.
- `dt` comes only from pacing or a replay (the lint of 2.3).

### V3. Rate invariance

Each scenario is played from the same inputs (in game time) with these `dt` lists: 256 (reference), 128, 64, 32 (60,
120, 240 a second), 53/54 (144 a second), 30 (256 a second), and jittered lists (random steps of 16 to 256, seeded and
logged), with the keyed generator (2.5) so that random outcomes match across rates. Against the 128 run (the reference
for live mode's own invariance) and against reference mode:

- **The event log matches.** The game logs every decision with its game time (`KF4_EVENT_LOG=FILE`): AI state changes,
  attack starts, hits and damage, spawns and deaths, timers firing, script commands, sound cues, item pickups. At every
  rate the same events in the same order, each within one update's `dt` of the 128 run's time (an event fires on the
  update that crosses its moment).
- **Continuous state within tolerance**: positions within 0.5 units, angles within 0.001 rad, at matching game times
  (to be tuned in stage 2 and written here), not growing over a run (checked at 10 minutes).
- **The memory diff** (`tools/dt_ramdiff.py`): game memory at matching game times, every differing word named from the
  decomp's symbols. Game state only: the sound chip's memory and voices (ico-audio's `S`, the sound driver's state)
  run on the sound's own thread and clock and differ at another rate by design; sound is judged by the event log's
  cues and their times. A whole-number word that differs by the ratio of the rates (2x between 128 and 64) is flagged as an
  unconverted counter automatically (Orpheus' method in Persona 3). Any word that differs and is not a ledger site's
  value fails the check.

### V4. Every system's scenario, measured in seconds

A scenario per system, reached by teleport, `--invincible`, `KF4_FX=creature=...` and a pad script, with numbers in
game time, required equal to reference mode's within one update's `dt` (times) or the V3 tolerance (distances):

- **every enemy type and boss** (the 78 enemy files): move and turn speed, time from noticing to attacking, wind-up,
  attack interval, damage dealt and taken, projectile speed and range, death time;
- **the player**: walk and run speed, turn rate, falls (heights, damage), ladders, water, swing timings for every
  weapon class, magic casting and every spell's projectile, item use, stamina and magic gauges' fill and drain;
- **the world**: doors, elevators, traps, falling items, gold, map changes, splashes, effects' lifetimes;
- **scripts and cutscenes**: each cutscene's length and end state; NPC dialogue;
- **menus**: cursor repeat rates, transitions, shops, saving and loading.

**Random odds**: every chance site is run many times (seeded, headless, hundreds to thousands of trials a site) in
reference mode and at 60, 144 and 240: the distribution of outcomes (attack choices, waits, damage spreads, drops)
must agree by a chi-squared test at 99%.

**Coverage**: the suite runs on a coverage build (`-DKF4_COVERAGE=ON`, `tools/dt_coverage.py`); every ledger site must
be executed by at least one scenario, or a scenario is added. For scale: one new-game run at 009 executes 967 of
the 5,730 sites (17%); the scenarios, not the conversions, are most of the testing work. The list of sites not reached is part of each stage's
report.

### V5. Movement and collision sweep

A walk-and-jump sweep over every map (the idea of Travis's `tools/jump_test.py`: hundreds of places a map, walking
into walls, off ledges, up stairs and ladders) at every `dt` list of V3: final positions within tolerance of
reference mode's; falls out of the world never more than reference mode's; every stair reference mode climbs, climbed.
Smaller steps slide past corners a whole pass's step jams on (Orpheus found this in Persona 3): where the sweep finds
one, the move tests the PS2's whole-pass reach and moves by the resolved share.

### V6. Animation

- At whole passes, bone transforms equal reference mode's (exactly at 256, within tolerance otherwise).
- Between, no pops: the largest change of a bone between two pictures bounded by its change over the pass.
- Every motion event (hit frames, sounds, effects) fires within one update of reference mode's time.

### V7. Hits

- Every weapon class against every enemy size, and every projectile, at each rate of V3: the same hits as at 128.
- Against reference mode: every hit reference mode lands, swept tests land too. The extra hits (a blade or an
  enemy's blow passing through a thin target between two passes) are counted and listed by weapon and enemy, as a
  record of how the game changed, with pictures of a few.
- No hit through a wall: every hit's sweep is checked against the map's collision between the weapon's start and the
  target.
- No more hits per swing than the game's own rules allow (every weapon class, against groups of enemies).

### V8. Extremes

- 500 pictures a second (`dt` of 15): no stalls, no drift (a still player stays still for an hour, a timer of an hour
  fires within a pass of an hour).
- 20 a second and 200 ms hitches: split into whole-pass updates; nothing tunnels or explodes.
- Soak: an hour of live play replayed from its steps gives the same hashes.

### V9. Pictures, sanitizers, unit tests

- Live mode at 60 and 144 against reference mode at matching game times: `tools/motion_compare.py` and
  `tools/flash_find.py` over the 50 scenarios; no flashes, nothing off beyond the continuous tolerance.
- Unit tests for every helper (bit for bit at `t == 1.0`; two half steps against one whole within tolerance;
  `gt_fall` on the PS2's positions at whole passes for any split; `gt_wait_chance` against the per-pass geometric
  distribution), the step split, the fraction tables.
- ASan + UBSan and TSan over V1's and V4's suites (`docs/port/SANITIZERS.md`).
- GPU-assisted validation on an NVIDIA tester's machine, not the owner's (it takes the owner's PC down).

### V10. People

- The owner plays each stage's systems in a real window before the stage is done, against a checklist written with
  the stage.
- A test build for players with the setting on, its reports carrying the steps (2.9), before the default changes.

## 4. Stages

Each stage ends with its checks passing and a short results document beside this one.

| Stage | Work | Done when |
|---|---|---|
| **0. Tools** | `KF4_STATE_HASH`, `KF4_STATE_DUMP`, `KF4_EVENT_LOG`; `dt_census.py` and the ledger, every site with a proposed kind; `dt_ramdiff.py` with symbols, across builds; `dt_compare_builds.py`; `dt_lint.py`; pad scripts in game time; the coverage build; the keyed generator; two builds' memory made comparable (fixed EE windows for the game's globals) | ledger complete (every site listed); reference event logs and hashes recorded for the suite. The ledger's rows are reviewed folder by folder by the stage that converts them, before it converts them |
| **1. Framework** | `game_time` (sub-ticks, `t`, the helpers with their unit tests, the fraction tables, the step split); `GameLoop_Run` one update per picture in live mode with `dt` (nothing converted yet, so the game runs fast at high rates: live mode is developers' only); steps recorded in replays and reports | V1 bit for bit; V2; **the CPU cost of a real game update per picture measured** at 009, 022 and a typical map (the go or no-go gate, 5.2) |
| **2. Player, camera, input** | movement, turning, looking, falls, collision's reach rule, camera follow and shake, the player's timers; the cinematic camera (`game/cinematic.c`, Holyland's) steps by game time instead of the wall clock, so that its runs repeat (stage 0 found them the only suite runs that do not) | V1–V3, V5 for the player; input-to-screen lag measured; owner plays |
| **3. Animation** | fractional playback, keyframe blending, motion events at their crossing; the arm, held weapon, weapon trail | V6; V1–V3 |
| **4. Entities and enemies** | the shared entity code (`entity/`, `effect/shot.c`), swept hits, then the 78 enemy files one at a time: timers, chances, AI | each enemy's V4 scenario and odds; V3's event log and memory diff clean for it; V7; V1 |
| **5. The world** | effects, map objects, items, gold, splashes, wobble, fades, water, the game clock | V4 world scenarios; V3 |
| **6. Scripts and cutscenes** | the interpreter's waits and script-driven moves in game time | every cutscene's V4 numbers; V3 |
| **7. Menus and HUD** | cursor repeats, transitions, the HUD's animations | menu scenarios; V3 |
| **8. The renderer** | live mode draws real frames only; the owner decides whether pictures between frames are removed | V9's pictures; speed against today's at the owner's settings |
| **9. Release** | a test build for players; the default changes after the owner's sign-off | V10; no open live-mode reports |

Live mode is wrong until every stage is done (a half-converted game runs some systems fast at high rates), so it is a
developers' switch (`KF4_GAME_DT=1`) until stage 9, and each stage's checks run in it with the unconverted systems
listed as expected failures in the ledger.

Stages 4 and 5 parallelize well: one enemy or system per change, each with its scenario, reviewed against the ledger
rows it closes.

## 5. Decisions and risks

### 5.1 Decisions for the owner

- **Hits (decided 2026-12-11: a hit is a hit).** Hits are swept (2.2), for the player and the enemies alike, so they
  do not depend on the rate. The PS2's misses of a blow passing between two passes were a side effect of testing 30
  times a second, not the game's design, and testing once a picture without sweeps would make the game play
  differently at every rate. V7 counts the hits gained, checks walls and the game's per-swing rules.
- **The setting's name and default** until stage 9 ("Game Timing: Original / Smooth" proposed).
- **Pictures between frames** after stage 8: removed, or kept for reference mode.
- **Random sequences.** In live mode the odds are the PS2's but the sequence of draws is not; a player can't rely on
  the PS2's exact random outcomes from the same inputs (nobody does today: input timing differs every run).

### 5.2 Risks

- **CPU cost.** A real game update (logic, VU1 maths, the packet stream, the scene build) costs many times a picture
  between frames. Today's unlocked rates (400+ a second) may not be reachable. Measured in stage 1 before any
  conversion: if it costs too much for the rates players use, the plan stops or the costly parts of an update are cut
  first.
- **Missed sites.** The ledger, the event log, the memory diff and coverage are the defence; a site found later goes
  into the ledger with the scenario that would have caught it.
- **Collision at small steps** (V5) and **hits** (V7: sweeps through walls, swings hitting more often than their rules allow).
- **Floating point across platforms**: V2 on all three.
- **Mods**: the interface ID changes per stage that changes signatures; authors told before each.
- **Patch size**: thousands of changed lines in `patches/`, one patch file per game folder as now
  (`tools/patches.py`), each stage in its own commits.

### 5.3 Size

The ledger's count (stage 0): 5,730 sites, of which 268 in code nothing calls (marked once, not converted), 195 run
only outside the game loop (at boot, in the PC's own calls), and 2,210 in the enemies; 4,177 (about three quarters)
reached through the creatures' and effects' tables of handlers, so a pattern
converted once covers many of them. Still 5,000 to 10,000 changed lines of patches; months of work, most of it the
enemies (stage 4) and the scenarios that cover them. For scale: Izanagi's conversion of
Persona 4 (free roam, dungeons, events, some menus; not battles) was about 3,400 added lines over 6 days.

## 6. Considered and not chosen

- **A fixed tick for decisions, delta time for motion only**: exact decision parity, but it is a fixed-step game
  with smooth motion, not delta time: AI, timers and hits still move in 1/30 s steps.
- **Fixed substeps** (2, 4 or 8 passes per PS2 pass): deterministic without recording steps, but rates like 144
  still need pictures between frames.
- **Prediction only** (the game at 30, the player's camera and movement predicted at draw time, as instant mouse look
  does for turning): far less work and much of the felt gain, but the world still moves at 30 and pictures between
  frames stay.
