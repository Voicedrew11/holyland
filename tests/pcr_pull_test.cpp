// The scene renderer's pictures between by pull (port/gs/pc/pcr_pull.h): a picture is made unless its moment has
// passed or the next moment offered is no later than it would be ready; and, over a run of moments on a GPU slower than
// they come, as many are made as the GPU draws, none of them for a moment already gone.
#include "pcr_pull.h"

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
            nearer++;
            break;
        }
    }
    // about a second of moments, 10 ms each: about 100 made
    CHECK(made >= 95 && made <= 105);
    CHECK(made + passed + nearer == 240);
}

} // namespace

int main() {
    choices();
    slow_gpu();
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("pcr_pull: ok\n");
    return 0;
}
