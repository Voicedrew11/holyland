// Normal maps from brightness (port/gs/scene/normal_map.h)
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "normal_map.h"

namespace {

int failures = 0;

#define CHECK(x)                                                          \
    do {                                                                  \
        if (!(x)) {                                                       \
            fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #x); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

uint32_t grey(uint32_t v) {
    return v | v << 8 | v << 16 | 0xFF000000u;
}
int nx(uint32_t c) {
    return int(c & 0xFF) - 128;
}
int ny(uint32_t c) {
    return int((c >> 8) & 0xFF) - 128;
}

// 8 x 8, brighter along U (or along V)
std::vector<uint32_t> ramp(bool along_u) {
    std::vector<uint32_t> t(64);
    for (uint32_t y = 0; y < 8; y++) {
        for (uint32_t x = 0; x < 8; x++) {
            t[y * 8 + x] = grey((along_u ? x : y) * 32);
        }
    }
    return t;
}

} // namespace

int main() {
    using scn::Edge;
    const scn::HeightMap wrapped = {8, 8, Edge::wrap, Edge::wrap}, clamped = {8, 8, Edge::clamp, Edge::clamp};

    for (uint32_t c : scn::normal_map_from(std::vector<uint32_t>(64, grey(90)), wrapped, 4.0f)) {
        CHECK(c == 0xFFFF8080u);
    }

    // rising along U: the normal leans back along U alone
    auto u = scn::normal_map_from(ramp(true), clamped, 4.0f);
    CHECK(u.size() == 64);
    CHECK(nx(u[3 * 8 + 3]) < -10 && ny(u[3 * 8 + 3]) == 0);
    auto v = scn::normal_map_from(ramp(false), clamped, 4.0f);
    CHECK(ny(v[3 * 8 + 3]) < -10 && nx(v[3 * 8 + 3]) == 0);

    // wrapped, the ramp's end meets its start: a fall there, a lean the other way
    auto w = scn::normal_map_from(ramp(true), wrapped, 4.0f);
    CHECK(nx(w[size_t{24}]) > 0);
    CHECK(nx(u[size_t{24}]) < 0);

    // halved: sizes, flat stays flat, opposite slopes cancel
    auto half = scn::normal_map_halved(std::vector<uint32_t>(64, 0xFFFF8080u), 8, 8);
    CHECK(half.size() == 16 && half[0] == 0xFFFF8080u);
    auto narrow = scn::normal_map_halved(std::vector<uint32_t>(8, 0xFFFF8080u), 1, 8);
    CHECK(narrow.size() == 4);
    std::vector<uint32_t> ridge = {0xFFC08040u, 0xFFC080C0u, 0xFFC08040u, 0xFFC080C0u};
    auto flat = scn::normal_map_halved(ridge, 2, 2);
    CHECK(flat.size() == 1 && std::abs(nx(flat[0])) <= 1);

    CHECK(scn::normal_map_from(std::vector<uint32_t>(10), wrapped, 4.0f).empty());
    CHECK(scn::normal_map_halved({}, 0, 0).empty());
    return failures ? 1 : 0;
}
