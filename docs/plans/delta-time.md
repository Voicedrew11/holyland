# Delta time: the game at the screen's rate

Plan, 2026-12-11. Nothing here is built yet.

The goal: King's Field IV's game logic moves on with the real time each displayed picture covers, at any rate (30 to
500 a second, VRR included), so every picture is a real game frame and input is read for every picture. With:

- **Parity**: the game plays as the PS2's does. Every decision (hits, AI, timers, scripts, random draws) happens at the
  same moments in game time as on the PS2; movement follows the same paths.
- **A reference mode that is the PS2's game bit for bit**, kept forever: every existing test still proves what it
  proves today.
- **Determinism**: the same inputs and the same sequence of time steps give the same game, on every run and platform.
- **No bug left by a missed site**: every place the game counts frames is listed, classified and tested before the
  work is called done (the ledger, below).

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
- **The census** (rough patterns, `tools/dt_census.py` in stage 0 replaces it with a complete list):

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
- **Outside the C**: the disc's scripts wait in passes (the script interpreter, `script/script.c`); motion data is keyed
  per pass (`model/model_motion.c`, `model/motion.c`).

## 2. Design

### 2.1 Game time in whole sub-ticks

A pass of the PS2's game (1/30 s) is **256 sub-ticks**. Every time step `dt` is a whole number of sub-ticks; the
floats the game uses are `dt / 256.0f`, exact in binary floating point. So:

- scaling by `dt` loses nothing at the step itself, and the same sequence of steps always gives the same floats;
- a run is replayed exactly from its inputs and its list of steps (recorded with the inputs, 2.8);
- the reference mode's step, 256, is exactly 1.0.

Steps are clamped to 1..256 sub-ticks (1/7,680 s to 1/30 s). A picture that took longer than 1/30 s runs whole passes
until the time is spent (the catch-up), never one long step: no tunnelling through floors after a hitch.

### 2.2 Two kinds of update: continuous every picture, discrete on the tick

The game keeps a **tick**: a whole 1/30 s of game time, counted by an accumulator of sub-ticks. The tick is the PS2's
pass. Every site in the game is one of two kinds:

- **Continuous** (positions, velocities, rotations, the camera, animation playback, fades, UV scrolls, oscillators):
  advances by `dt` on every picture, through the helpers (2.3).
- **Discrete** (counters, timers, waits, `rand()`, AI decisions, triggers, state machines, script commands, sound
  cues, `frame_counter`): runs **only on ticks**, exactly as on the PS2, once per tick.

So the AI decides, the swing's wind-up counts, `rand()` is drawn, and the scripts step at the PS2's moments in game
time, at any picture rate. The 118 "every Nth pass" checks keep their meaning because `frame_counter` counts ticks.
Parity of decisions is then exact by construction, and the tests (section 3) can demand exact equality of all
discrete state rather than "close enough".

`GameLoop_Run` becomes a per-picture loop. The continuous parts of each update run every picture; the discrete parts
run when the accumulator crosses a tick. Most updates split into the two inside their own function (a patch per
function), not by reordering the loop: the order of updates within a tick stays the PS2's.

### 2.3 The helpers (the only way the game's maths changes)

`port/include/port/game_time.h` with `game/game_time.c`, written and unit-tested before any conversion. Each is exact
at `dt == 256` (the PS2's own expression, bit for bit) and correct for any other step:

| Helper | The PS2's per-pass form | With dt (in passes, `t = dt / 256`) |
|---|---|---|
| `gt_move(&x, v)` | `x += v` | `x += v * t` |
| `gt_fall(&x, &v, a)` | `v += a; x += v` (semi-implicit Euler) | `x += v*t + a*t*(t+1)/2; v += a*t`: lands on the PS2's positions at every whole pass whatever the steps between (in exact arithmetic; within rounding in floats) |
| `gt_decay(&v, f)` | `v *= f` | `v *= powf(f, t)` |
| `gt_approach(&x, target, k)` | `x += (target - x) * k` | `x += (target - x) * (1 - powf(1 - k, t))`; the PS2's expression when `t == 1` |
| `gt_turn(&a, rate)` | `a += rate`, wrapped | the same with `rate * t`, wrapped |
| `gt_tick()` | (each pass) | true on the pictures where a tick falls; the discrete code runs under it |

Rules, checked by review and by a lint (`tools/dt_lint.py`, stage 0):

- converted code has no raw per-pass arithmetic on a ledger site: only the helpers;
- no `dt` reaches discrete code;
- no clock is read in game code: `dt` comes only from the port's pacing (or a replay's list).

### 2.4 What each system becomes

- **Player and camera** (`player/`, `GameLoop_UpdateCamera`, `GameLoop_UpdateCameraShake`): walking, turning, looking,
  falling, the camera's follow and shake are continuous. Attacks, magic, item use and interactions start and resolve on
  ticks; their arm animation is continuous.
- **Collision** (`collision/`, `player/player_collision.c`, `entity/entity_collision.c`): run with every continuous
  move. A step is never longer than a pass (2.1), so the PS2's reach assumptions (`fall_speed + 75.0f`) hold.
  Smaller steps can slide past corners a whole pass's step jammed against (Orpheus found this in Persona 3): the PS2's
  pass-sized reach is tested and the move made by the resolved share, so a wall stops the player where the PS2's does.
- **Animation** (`model/`): playback position in passes is a float; bone transforms are taken between the two
  keyframes about it (positions blended, rotations by nlerp). Events keyed to a frame of motion (hits, sounds, effects)
  fire on the tick that crosses their frame.
- **Entities and enemies** (`entity/`, `enemy/`, 78 files): movement and turning continuous; thinking, attack timing,
  hit checks and `rand()` on ticks. One enemy file at a time.
- **Hits**: checked on ticks, as on the PS2 (decision 5.1).
- **Effects, shots, map objects, items, gold, splashes, wobble, fades, water** (`effect/`, `map_object/`, `item/`):
  motion continuous, spawning and lifetimes on ticks.
- **Scripts** (`script/`): the interpreter runs on ticks; waits count ticks. Commands that move something over a number
  of passes become continuous moves to the same place at the same tick.
- **Sound** (`Sound_Update`): on ticks. Volume ramps may be made continuous later.
- **Menus and HUD**: stay on ticks at first (their latency is a pass at most; Orpheus measured the gain there at about
  8 ms). Stage 7 may convert the cursor.
- **Input**: read every picture. Sticks feed continuous movement at once; button presses are latched and consumed by the
  next tick, so no press is lost or seen twice.

### 2.5 Pacing and the renderer

- **Reference mode**: today's loop, untouched (30 passes a second, pictures between frames as now).
- **Live mode**: one game pass per displayed picture. `Display_SwapBuffers`' vsync wait becomes the port's present; the
  step is the measured time since the last picture, quantized to sub-ticks. The PS2's 60 Hz vblank stays for what runs
  on it below the game (the IOP sound side, timers, the disc), on the port's own clock as now.
- **Pictures between frames are not used in live mode.** They stay for reference mode until stage 8, where the owner
  decides whether to remove them (about 5,500 lines of their own and hundreds woven through the renderer).

### 2.6 Saves, save states and replays

- **Game saves and quick saves** are written only on a tick with the accumulator at zero: the save image is the PS2's,
  unchanged in format; old saves load; new saves load in older builds.
- **Save states** add the accumulator and the live mode's state (build-tied already).
- **Pad scripts and recorded input** move from vblank numbers to game time (ticks and sub-ticks), with the list of
  steps when recorded in live mode. Old scripts are read as reference-mode scripts.

### 2.7 Mods

- The game interface ID (`modding/game_interface.txt`) changes when the converted functions' signatures do: mods are
  rebuilt for it.
- The mod API gains `hl_game_dt()` and `hl_game_tick()`, and `docs/port/MODDING.md` says which functions run every
  picture and which on ticks. A mod that counts calls of a per-picture function as passes is wrong in live mode: the
  docs say so, and the example mods are converted.

### 2.8 Recording steps for bug reports

The F1 "Report an Issue" file and the crash report include the timing mode and the last few seconds of steps and
inputs, so a live-mode bug report can be replayed exactly here.

## 3. Validation

Each check runs on every patch to `patches/` once its stage is reached (CI for the headless ones; the real-window ones
on the owner's machine). No stage is done until its checks pass.

### V0. The ledger: every site listed, classified, tested

`tools/dt_census.py` writes `docs/plans/delta-time-ledger.tsv`, one row a site:
`file, function, line, the code, class, status, the scenario that runs it`.

- **Found two ways**: the patterns of section 1, and a compiler pass (libclang over the decomp's C) listing every
  write to memory that is not a local (globals, fields through pointers) in every function reachable from
  `GameLoop_Run`'s updates, by the call graph. Each is checked against the other.
- **Classes**: continuous; discrete (tick only); decay or smoothing (needs `gt_decay`/`gt_approach`); threshold on a
  continuous value (the limit clamped, the event on the tick); not frame-tied (with a reason).
- **No site unclassified**, and a patch that touches a function updates its rows (a CI check compares the ledger's
  functions with the patches' functions).
- **Every row names a scenario that executes it** (V4's coverage).

### V1. Reference parity: bit for bit

Reference mode must be today's game exactly:

- a **state hash every tick** (`KF4_STATE_HASH=1`: the game's memory, port-side regions left out, hashed and logged
  per tick) equal to today's build's over every pad script in `tests/`, the 50 scenarios (`tools/scene_scenarios.py`),
  `tools/boot_test.py`, `tools/frame_test.py`, `tools/state_test.py`;
- pictures byte for byte today's (`--dump-frames`, `tools/map_tour.py`).

### V2. Determinism

- The same inputs and the same list of steps give the same state hashes: twice on one machine, and Linux, Windows and
  macOS ARM against each other (CI).
- Build flags pinned for game code: no fast-math, `-ffp-contract=off`, the PS2-exact maths library; the flags are
  checked by CI, not trusted.
- `dt` comes only from the pacing or a replay (the lint of 2.3).

### V3. Rate invariance: the parity proof

Each scenario is played from the same inputs (in game time) with these step lists: 256 (reference), 128, 64, 32 (2,
4, 8 steps a pass), 53/54 (the steps of 144 a second), and jittered lists (random steps of 16 to 256, seeded and
logged). At every tick, against reference mode:

- **all discrete state exactly equal**: counters, timers, AI and script state, the random generator's state, HP and MP,
  inventory, flags, `frame_counter`;
- **continuous state within a stated tolerance** (positions within 0.5 units, angles within 0.001 rad, to be tuned in
  stage 2 and written here), and with no growth over a run (checked at 10 minutes);
- **the memory diff** (`tools/dt_ramdiff.py`): game memory at each tick boundary against reference mode, every
  differing word named from the decomp's symbols. A whole-number word that differs by the ratio of steps (2x at 128) is
  flagged as an unconverted counter automatically (Orpheus' method in Persona 3); any other differing word outside the
  ledger's continuous sites fails the check.

Because decisions are discrete by design (2.2), most of memory must match exactly, which keeps this check strong.

### V4. Every system's scenario, measured in seconds

A scenario per system, reached by teleport, `--invincible`, `KF4_FX=creature=...` and a pad script, with numbers
measured in game time and required equal to reference mode's:

- **every enemy type and boss** (the 78 enemy files): move and turn speed, time from noticing to attacking, wind-up,
  attack interval, damage dealt and taken, projectile speed and range, death time;
- **the player**: walk and run speed, turn rate, jump and fall (heights, damage), ladders, water, swing timings,
  every weapon class's attack, magic casting and every spell's projectile, item use, stamina and magic gauges;
- **the world**: doors, elevators, traps, falling items, gold, map changes, splashes, effects' lifetimes;
- **scripts and cutscenes**: each cutscene's length and end state; NPC dialogue;
- **menus**: opening, navigation, the shops, saving and loading.

**Coverage**: the suite runs on a coverage build (clang `--coverage` over the game's code); every ledger site must be
executed by at least one scenario, or a scenario is added. The list of sites not reached is part of each stage's
report.

### V5. Movement and collision sweep

A walk-and-jump sweep over every map (the idea of Travis's `tools/jump_test.py`: hundreds of places a map, walking
into walls, off ledges, up stairs and ladders) at every step list of V3: final positions against reference mode
within tolerance; falls out of the world never more than reference mode's; every stair climbed that reference mode
climbs.

### V6. Animation

- At whole passes, bone transforms equal reference mode's (exactly in reference mode, within tolerance at other steps).
- Between, no pops: the largest change of any bone between two pictures bounded by its change over the pass.
- Every motion event (hit frames, sounds, effects) fires on the same tick as in reference mode.

### V7. Extremes

- 500 pictures a second (steps of 15 sub-ticks): no stalls, no drift (a still player stays still for an hour).
- 20 a second and 200 ms hitches: the catch-up runs whole passes; nothing tunnels or explodes.
- Soak: an hour of live mode's play replayed from its steps gives the same hashes as the live run.

### V8. Pictures

- Live mode at 60 against reference mode at the same ticks: `tools/motion_compare.py` and `tools/flash_find.py` over
  the 50 scenarios; no picture off by more than the continuous tolerance allows, no flashes.
- The owner judges the look in a real window (CLAUDE.md, "Testing graphics").

### V9. Sanitizers and unit tests

- Unit tests for every helper (exact at 256; two half steps against one whole within tolerance; `gt_fall` on the PS2's
  positions at whole passes for any partition), the accumulator, the step clamp and catch-up.
- ASan + UBSan and TSan builds over V1's and V4's suites (`docs/port/SANITIZERS.md`).
- GPU-assisted validation on an NVIDIA tester's machine, not the owner's (it takes the owner's PC down).

### V10. People

- The owner plays each stage's systems in a real window before the stage is done, against a checklist written with
  the stage.
- A test build for players with the setting on, with the F1 report carrying the steps (2.8), before the setting's
  default changes.

## 4. Stages

Each stage ends with its checks passing and a short results document beside this one, as the scene renderer's slices
did.

| Stage | Work | Done when |
|---|---|---|
| **0. Tools** | `KF4_STATE_HASH`; `dt_census.py` and the ledger, every site classified and reviewed; `dt_ramdiff.py` with symbol names; `dt_lint.py`; pad scripts in game time; the coverage build | ledger complete; reference hashes recorded for the whole suite |
| **1. Framework** | `game_time` (sub-ticks, accumulator, `gt_tick`, the helpers with their unit tests); `GameLoop_Run` a per-picture loop with everything still on ticks; live-mode pacing; steps recorded in replays and reports | V1 bit for bit; V2; live mode runs with no visible change; **the CPU cost of a real game pass per picture measured** at 009, 022 and a typical map (the go or no-go gate: 5.2) |
| **2. Player and camera** | movement, turning, looking, falling, collision's reach rule, camera follow and shake, input every picture | V1–V3 and V5 for the player; input-to-screen lag measured before and after; owner plays |
| **3. Animation** | fractional playback, keyframe blending, motion events on ticks; the arm, held weapon, weapon trail | V6; V1–V3 |
| **4. Entities and enemies** | the shared entity code (`entity/`, `effect/shot.c`), then the 78 enemy files one at a time | each enemy's V4 scenario; V3's memory diff clean for that enemy; V1 |
| **5. The world** | effects, map objects, items, gold, splashes, wobble, fades, water | V4 world scenarios; V3 |
| **6. Scripts and cutscenes** | interpreter on ticks, script-driven moves continuous | every cutscene's V4 numbers; V3 |
| **7. Menus and HUD** (optional) | the cursor's response | menu scenarios; owner decides if it's worth it |
| **8. The renderer** | live mode draws real frames only; the owner decides whether pictures between frames are removed | V8; speed measured against today's at the owner's settings |
| **9. Release** | test build for players; the setting's default changes after the owner's sign-off | V10; no open live-mode reports |

Stages 4 and 5 parallelize well: one enemy or system per change, each with its own scenario, reviewed against the
ledger rows it closes.

## 5. Decisions and risks

### 5.1 Decisions for the owner

- **Hits on ticks or every picture.** On ticks (the default here) keeps the PS2's combat exactly: a blow lands on the
  PS2's tick. Every picture would make hits as fine as the pictures, which changes how combat plays (parry and dodge
  windows, thin weapons passing through).
- **The setting's name and default** until stage 9 ("Game Timing: Original / Smooth" proposed).
- **Pictures between frames** after stage 8: removed, or kept for reference mode.
- **Menus** (stage 7) at all.

### 5.2 Risks

- **CPU cost.** A real game pass (logic, VU1 maths, the packet stream, the scene build) costs many times a picture
  between frames. Today's unlocked rates (400+ a second) may not be reachable with real frames. Measured in stage 1,
  before any conversion: if a real pass costs too much for the rates players use, the plan stops there or the costly
  parts of a pass are found and cut first.
- **Missed sites.** The ledger, the memory diff and coverage are the defence; any site found later is added to the
  ledger with the scenario that would have caught it.
- **Collision at small steps.** Corners and seams behave differently with smaller moves (2.4); V5 is the check.
- **Floating point across platforms.** V2 runs on all three.
- **Mods.** The interface ID changes once per stage that changes signatures; mod authors are told before each.
- **Patch size.** Thousands of changed lines in `patches/`; kept as one patch file per game folder as now
  (`tools/patches.py`), each stage's changes in their own commits.

### 5.3 Size

A rough guess, to be replaced by the ledger's count in stage 0: 1,500 to 2,500 real sites; 5,000 to 10,000 changed
lines of patches; months of work, most of it the enemies (stage 4) and their scenarios. For scale: Izanagi's
conversion of Persona 4 (free roam, dungeons, events, some menus; not battles) was about 3,400 added lines over 6 days.

## 6. Considered and not chosen

- **Variable steps without a tick** (every site `× dt`, decisions included): decisions would move with the rate,
  reaction times and windows change, and parity can only be "close". The tick of 2.2 keeps decisions exact.
- **Fixed substeps only** (2, 4 or 8 passes per PS2 pass, pictures between frames for the rest): deterministic
  without recording steps, but rates like 144 still need interpolation. The sub-tick design includes it as V3's fixed
  step lists.
- **Prediction only** (the game at 30, the player's camera and movement predicted at draw time, as instant mouse look
  does for turning): far less work and most of the felt gain, but the world still moves at 30 and pictures between
  frames stay. A worthwhile step on its own before or instead of this plan.
