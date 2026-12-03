// The scene renderer's pictures between by pull (docs/plans/pull-pacing.md): kf4-pc makes a picture between whenever
// the GPU has room for it, as a game's renderer draws whenever it can, and of the moments gs.c offers it draws the one
// its picture will be shown nearest to. Nothing is left out for what it is predicted to cost, nothing held back to
// leave room for another picture, nothing retried: a GPU too slow for every moment offered shows as many as it draws.
// A game frame's own picture is always made, as before.
//
// What is still estimated is only when a picture begun now is ready (the budget's measures, pcr_budget.h): it says
// which moment to draw, and how late to begin it so that the mouse's hand is taken as late as it can be. It never
// says whether one is drawn.
//
// KF4_SCN_PULL=0: the budget's admission as before (PictureBudget::admit), for comparing.
//
// Header only, no state.
#pragma once

#include <cstdint>

namespace pcr {

// The most pictures in flight on the GPU when kf4-pc begins a picture between: one, the picture before it. More
// queued would each wait for the one before, shown later than the moment they were drawn for.
constexpr uint64_t PULL_IN_FLIGHT_MOST = 1;

// What kf4-pc does with a picture between it has taken
enum class PullChoice : uint8_t {
    make,         // drawn now
    passed,       // its moment has gone: it would show the past
    later_nearer, // the moment offered after it is no later than this one would be ready: that one is drawn instead
};

// The picture between shown at shown_s, taken at now_s, ready at ready_at_s if begun now (after the GPU's work queued
// before it: PictureBudget::done_s); next_shown_s the next picture between offered behind it (0: none offered yet).
// All in port_wall_seconds.
inline PullChoice pull_choice(double now_s, double shown_s, double ready_at_s, double next_shown_s) {
    if (shown_s <= now_s) {
        return PullChoice::passed;
    }
    if (next_shown_s > shown_s && next_shown_s <= ready_at_s) {
        return PullChoice::later_nearer;
    }
    return PullChoice::make;
}

} // namespace pcr
