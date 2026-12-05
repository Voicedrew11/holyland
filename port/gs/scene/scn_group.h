// Program 0x280's skins and shines grouped (enemies, NPCs, the arm). The game sends each batch of a skinned part as two
// draws, lit and textured, then the sphere-mapped shine over it, so the pipeline changes at every draw and no two can
// share an indirect draw. Where the builder finds a pair order-independent (the skin opaque and writing Z, both tested
// GEQUAL), the draws of a run of such pairs are drawn all skins first, then all shines: each shine passes the Z test
// only where its own skin is still frontmost, which is where it showed before. Triangles tied in Z may differ.
#pragma once

#include <algorithm>
#include <cstdint>
#include <span>

namespace scn {

enum class SkinPass : uint8_t { none, skin, shine };

// Each run of draws marked skin or shine (D::skin_pass) reordered: its skins, then its shines, each in their order.
// An unmarked draw ends a run and nothing moves across it.
template <class D> void group_skin_passes(std::span<D> draws) {
    const auto marked = [](const D &d) { return d.skin_pass != SkinPass::none; };
    for (auto at = draws.begin(); at != draws.end();) {
        const auto first = std::find_if(at, draws.end(), marked);
        at = std::find_if_not(first, draws.end(), marked);
        std::stable_partition(first, at, [](const D &d) { return d.skin_pass == SkinPass::skin; });
    }
}

} // namespace scn
