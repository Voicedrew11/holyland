// Normal maps made from a texture's own brightness (the scene renderer's KF4_SCN_NORMALS): dark taken as deep, light
// as raised. Texels are RGBA8, red in the low byte. A normal map's red and green are the normal's X (along U) and Y
// (along V), 128 is 0 and 127 steps are 1; blue is its Z, out of the surface; alpha 255. A flat texture gives
// (128, 128, 255) everywhere.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace scn {

// What lies past a texture's edge: its other side, or the edge's texel again
enum class Edge : uint8_t { wrap, clamp };

struct HeightMap {
    uint32_t width = 0, height = 0;
    Edge across = Edge::wrap, down = Edge::wrap;
};

// The normal map of width * height texels. strength: the height of white over black, in texels. Empty if texels is
// smaller than the map or the map is empty.
std::vector<uint32_t> normal_map_from(std::span<const uint32_t> texels, const HeightMap &map, float strength);

// The next level down (each side halved, 1 at least): the average of the normals' slopes, so that bumps too fine for
// the level flatten out.
std::vector<uint32_t> normal_map_halved(std::span<const uint32_t> normals, uint32_t width, uint32_t height);

} // namespace scn
