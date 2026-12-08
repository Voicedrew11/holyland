# Pull pacing: the pictures between as many as the GPU draws (2026-12-03, branch `fix/pull-pacing`)

## Why

A player's flash recordings (60 Hz screen, a GPU of about 2 GB) showed microstutter while turning: the pictures
between the game's 30 frames a second came and went. Mostly the screen showed each game frame twice; every second or
so, for about a quarter of a second, every vblank had its own picture between, then none again.

That was slice 5's budget (`pcr_budget.h`, `docs/plans/scene-slice5-results.md`). A picture between was made only when
its predicted cost (the last pictures' 90th percentile, 1.1 times over) fitted before its time and before the next game
frame's picture; a kind left out that way was retried for 0.25 s, then left out for 1 s, 2 s, ... 16 s. On a GPU near its
limit the prediction nearly never fitted, and the retries were the bursts.

## What it is

`port/gs/pc/pcr_pull.h`, used by `Renderer::pull_between` (pcr.cpp). kf4-pc makes a picture between whenever the GPU
has room for it, as a game's renderer draws whenever it can:

- **Begun as late as before**: no sooner than its cost before its time (`between_begin_at_s`), so that the mouse's
  hand is taken as late as it can be; without slice 5's room kept for the next game frame's picture.
- **Once the GPU has room**: the picture before it alone in flight (`PULL_IN_FLIGHT_MOST`), waited for until the
  picture's time at most (`PictureWatch::wait_in_flight_at_most`).
- **Made**, unless its moment has passed (`passed`: it would show the past), or the next moment gs.c offers behind it
  is no later than this one would be ready (`later_nearer`: the GPU's queued work and the picture's cost,
  `PictureBudget::done_s`; that one is drawn instead). With one moment a vblank (60 and below) the second never
  happens.
- **Nothing else**: no leave-out for a predicted cost, no room kept for another picture, no retries. A game frame's
  own picture is always made, as before. The game is held by nothing new (the inbox's two vblanks, as before).

The prediction is now used only to choose which moment to draw and when to begin it, never whether to draw.

`KF4_SCN_PULL=0`: slice 5's admission (`PictureBudget::admit`), kept for comparing; to be removed once pull has been
played on. `--stats`: "scene renderer pictures between by pull" (made, passed, for a nearer moment; the waits for the
GPU's room).

`KF4_DIAG_GPU_COPIES=N` (developers'): N copies of a 4096 x 4096 image after every scene and picture the scene renderer
draws (`Drawer::slow_gpu`), a slower GPU for testing the pacing on a fast one. Lavapipe could not stand in: the
pipelines took minutes and the run ended in a device lost.

## Measured (2026-12-03, RX 9070 XT, real window, `KF4_DIAG_SPIN=3`, map 009:0 unless named, 20 s of play)

`~/.cache/kf4opt/run.sh`, the owner's settings (`frame_rate` monitor, adaptive sync, vsync, scale auto, SMAA T2x) or the
player's case (`frame_rate` 60, no adaptive sync). Game speed: 4,196 vblanks in 58.6-58.7 s of wall in every run.

**The player's case, 60 a second, the GPU slowed** (the picture between's GPU time with its margin: 15.4 ms at 50
copies, 17.3 at 90; the game frame's picture and scene about 6 + 6):

| | pictures between asked | left out | made | shown > half a vblank late |
|---|---|---|---|---|
| 50 copies, slice 5 | 2,278 | 795 (35%) | 1,483 | 24 |
| 50 copies, pull | 2,278 | 0 | 2,278 | 22 |
| 90 copies, slice 5 | 2,278 | 2,238 (98%) | 40 | 19 |
| 90 copies, pull | 2,278 | 1 | 2,277 | 19 |

At 90 copies slice 5 made almost none, and the GPU, mostly idle, lowered its clocks: the game frame's picture measured
19.1 ms (with margin) against 7.4 under pull.

**Unlocked, the GPU slowed (50 copies, no adaptive sync, a 170 Hz screen)**: slice 5 59.9 pictures a second (11.4 ms of
GPU a picture: the clocks down); pull 165.8 (5.6 ms a picture: the GPU busy, its clocks up), pictures done a median
1.2 ms before their time, spacing sd 4.75 ms (slice 5: 6.88). Before the choice took the GPU's queued work into
account (`done_s`, not the picture's cost from now), pull's pictures were done a median 2.6 ms late (sd 6.15).

**The owner's settings** (161.8 pictures a second shown in each run; the screen's VRR cap):

| | pictures between shown | shown > half a vblank late | spacing sd (ms) |
|---|---|---|---|
| 009, slice 5 (two runs) | 7,312 / 7,340 | 13 / 12 | 3.67 / 3.62 |
| 009, pull (three runs) | 7,328 / 7,346 / 7,346 | 43 / 13 / 12 | 4.30 / 3.64 / 3.61 |
| 099, slice 5 / pull | 7,341 / 7,343 | 9 / 9 | 3.63 / 3.64 |
| unlocked 009, slice 5 / pull | 7,338 / 7,343 | 15 / 14 | 3.62 / 3.63 |

No measurable change on the owner's GPU (the first pull run's 43 was not seen again).

## Not done

- gs.c still offers the moments (a vblank's phases); the renderer pulls among them. Moving the cameras' work onto
  kf4-pc, to draw any moment at all, is the further step; unlocked's 16 a vblank already leaves little between them.
- A fixed 60 Hz screen has one moment a game frame: a GPU that cannot draw both pictures in 33 ms still shows some
  game frames without one. Cheaper pictures (the menus' doubled rows, exact Z on small GPUs) are the remedy there.
- Slice 5's admission (`admit`, `fits`, `deadline_s`, `recover_own`, the retries) is still in the code behind
  `KF4_SCN_PULL=0`.

## Followed by: drawn when ready (2026-12-08)

Above 60 a second, pull's choice is replaced by `ready_choice`: begun at its moment, made however late, shown as soon
as drawn (`docs/port/PERFORMANCE.md`, "Built 2026-12-08: drawn when ready"). `KF4_DRAW_WHEN_READY=0`: pull as above.
