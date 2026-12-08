// The scene renderer's pictures between by pull (port/gs/pc/pcr_pull.h): a picture is made unless its moment has
// passed or the next moment offered is no later than it would be ready; and, over a run of moments on a GPU slower than
// they come, as many are made as the GPU draws, none of them for a moment already gone.
#include "pcr_pull.h"

#include <cmath>
#include <cstdio>

using namespace pcr;

namespace {

int failures = 0;

#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

void choices() {
    // ready before its moment: made, whatever comes after it
    CHECK(pull_choice(10.0, 10.010, 10.005, 0) == PullChoice::make);
    CHECK(pull_choice(10.0, 10.010, 10.005, 10.014) == PullChoice::make);
    // ready after its moment, nothing offered after it: made all the same (shown late rather than not at all)
    CHECK(pull_choice(10.0, 10.004, 10.010, 0) == PullChoice::make);
    // ready after its moment, and after the next one's too: the next one instead
    CHECK(pull_choice(10.0, 10.004, 10.010, 10.008) == PullChoice::later_nearer);
    // ready after its moment but before the next one's: made
    CHECK(pull_choice(10.0, 10.004, 10.010, 10.012) == PullChoice::make);
    // its moment gone, or now
    CHECK(pull_choice(10.0, 9.999, 10.001, 0) == PullChoice::passed);
    CHECK(pull_choice(10.0, 10.0, 10.001, 10.004) == PullChoice::passed);
    // a next moment that is not after it (a new frame's, or none told) does not count
    CHECK(pull_choice(10.0, 10.004, 10.010, 10.004) == PullChoice::make);
    CHECK(pull_choice(10.0, 10.004, 10.010, 9.0) == PullChoice::make);
}

// Moments every 1/240 s, a GPU that takes 10 ms a picture: kf4-pc takes each moment in turn when the GPU is done with
// the one before, as pull_between does. As many are made as 10 ms pictures fit, each begun before its moment.
void slow_gpu() {
    const double step = 1.0 / 240.0, cost = 0.010;
    double gpu_free = 0;
    int made = 0, passed = 0, nearer = 0;
    for (int i = 0; i < 240; i++) {
        const double shown = 0.050 + i * step, next = shown + step;
        const double now = gpu_free; // (begun once the GPU has room)
        switch (pull_choice(now, shown, now + cost, i + 1 < 240 ? next : 0)) {
        case PullChoice::make:
            CHECK(now < shown);
            gpu_free = now + cost;
            made++;
            break;
        case PullChoice::passed:
            passed++;
            break;
        case PullChoice::later_nearer:
        case PullChoice::later_due:
            nearer++;
            break;
        }
    }
    // about a second of moments, 10 ms each: about 100 made
    CHECK(made >= 95 && made <= 105);
    CHECK(made + passed + nearer == 240);
}

// Drawn when ready: made unless the next moment has come too by the time kf4-pc takes it
void ready_choices() {
    // its moment come, the next not yet: made, however late it will be ready
    CHECK(ready_choice(10.005, 10.004, 10.008) == PullChoice::make);
    CHECK(ready_choice(10.004, 10.004, 0) == PullChoice::make);
    // taken after the next moment too: the next, newer, instead
    CHECK(ready_choice(10.009, 10.004, 10.008) == PullChoice::later_due);
    CHECK(ready_choice(10.008, 10.004, 10.008) == PullChoice::later_due);
    // a next moment that is not after it (a new frame's, or none told) does not count
    CHECK(ready_choice(10.009, 10.004, 10.004) == PullChoice::make);
    CHECK(ready_choice(10.009, 10.004, 0) == PullChoice::make);
}

// A player's case (F8 flashes, 2026-12-08): a 120 Hz screen, a moment each refresh, each game frame's first picture
// between 12 ms of GPU (the frame's own work before it) and the others 3 ms: 21 ms in each 33. Each picture is begun at
// its moment once the GPU has room and goes to the first refresh after it is done (vsync's queue, one a refresh), the
// pictures timed ahead_s before their refresh. Drawn when ready, every moment is made and no refresh goes without a new
// picture: the slow picture is shown late by its own lateness, and the cheap ones after it catch up.
void game_frame_heavy() {
    const double refresh = 1.0 / 120.0, ahead = 0.016, start = 0.1;
    double gpu_free = 0;
    long last_slot = -1;
    int made = 0, empty = 0;
    for (int i = 0; i < 480; i++) {
        const double moment = start + i * refresh, next = moment + refresh;
        const double now = moment > gpu_free ? moment : gpu_free;
        if (ready_choice(now, moment, next) != PullChoice::make) {
            continue;
        }
        const double done = now + (i % 4 == 0 ? 0.012 : 0.003);
        gpu_free = done;
        long slot = long(std::ceil((done - start - ahead) / refresh - 1e-9));
        slot = slot > last_slot + 1 ? slot : last_slot + 1;
        if (last_slot >= 0) {
            empty += int(slot - last_slot - 1);
        }
        last_slot = slot;
        made++;
    }
    CHECK(made == 480);
    CHECK(empty == 0);
}

} // namespace

int main() {
    choices();
    slow_gpu();
    ready_choices();
    game_frame_heavy();
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("pcr_pull: ok\n");
    return 0;
}
