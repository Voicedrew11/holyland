#include "normal_map.h"

#include <algorithm>
#include <cmath>

namespace scn {
namespace {

// A texel of a width * height image, past its edges as Edge says
class Reader {
public:
    Reader(const std::vector<float> &values, const HeightMap &map) : values_(values), map_(map) {}

    float at(int x, int y) const {
        return values_[size_t(inside(y, int(map_.height), map_.down)) * map_.width +
                       size_t(inside(x, int(map_.width), map_.across))];
    }

private:
    static int inside(int i, int size, Edge edge) {
        if (edge == Edge::clamp) {
            return std::clamp(i, 0, size - 1);
        }
        return ((i % size) + size) % size;
    }

    const std::vector<float> &values_;
    const HeightMap &map_;
};

float brightness(uint32_t c) {
    return (0.299f * float(c & 0xFF) + 0.587f * float((c >> 8) & 0xFF) + 0.114f * float((c >> 16) & 0xFF)) / 255.0f;
}

uint32_t encode(float x, float y) {
    float length = std::sqrt(x * x + y * y + 1.0f);
    auto signed_byte = [](float v) { return uint32_t(std::clamp(std::lround(v * 127.0f) + 128L, 1L, 255L)); };
    auto byte = [](float v) { return uint32_t(std::clamp(std::lround(v * 255.0f), 0L, 255L)); };
    return signed_byte(x / length) | signed_byte(y / length) << 8 | byte(1.0f / length) << 16 | 0xFF000000u;
}

// A 3 x 3 blur (1 2 1) with its texels step apart
std::vector<float> blurred(const std::vector<float> &heights, const HeightMap &map, int step) {
    Reader read(heights, map);
    std::vector<float> out(heights.size());
    for (int y = 0; y < int(map.height); y++) {
        for (int x = 0; x < int(map.width); x++) {
            float sum = 0.0f;
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    sum += read.at(x + dx * step, y + dy * step) * float((2 - std::abs(dx)) * (2 - std::abs(dy)));
                }
            }
            out[size_t(y) * map.width + size_t(x)] = sum / 16.0f;
        }
    }
    return out;
}

// The brightness as heights that follow the shapes (stones, cracks), not the grain: a texel's or two's detail is
// blurred away (a palette's dithering and speckle would come out as pits), the broader shapes counted over it
std::vector<float> shapes(const std::vector<float> &brightnesses, const HeightMap &map) {
    std::vector<float> fine = blurred(blurred(brightnesses, map, 1), map, 1);
    std::vector<float> middle = blurred(fine, map, 2);
    std::vector<float> broad = blurred(middle, map, 4);
    for (size_t i = 0; i < fine.size(); i++) {
        fine[i] = 0.25f * fine[i] + 0.5f * middle[i] + 1.5f * broad[i];
    }
    return fine;
}

} // namespace

std::vector<uint32_t> normal_map_from(std::span<const uint32_t> texels, const HeightMap &map, float strength) {
    size_t count = size_t(map.width) * map.height;
    if (count == 0 || texels.size() < count) {
        return {};
    }
    std::vector<float> heights(count);
    std::transform(texels.begin(), texels.begin() + std::ptrdiff_t(count), heights.begin(), brightness);
    std::vector<float> smooth = shapes(heights, map);
    Reader h(smooth, map);
    std::vector<uint32_t> out(count);
    for (int y = 0; y < int(map.height); y++) {
        for (int x = 0; x < int(map.width); x++) {
            // Sobel: the height's change a texel along U and along V
            float du = (h.at(x + 1, y - 1) - h.at(x - 1, y - 1) + 2.0f * (h.at(x + 1, y) - h.at(x - 1, y)) +
                        h.at(x + 1, y + 1) - h.at(x - 1, y + 1)) / 8.0f;
            float dv = (h.at(x - 1, y + 1) - h.at(x - 1, y - 1) + 2.0f * (h.at(x, y + 1) - h.at(x, y - 1)) +
                        h.at(x + 1, y + 1) - h.at(x + 1, y - 1)) / 8.0f;
            out[size_t(y) * map.width + size_t(x)] = encode(-du * strength, -dv * strength);
        }
    }
    return out;
}

std::vector<uint32_t> normal_map_halved(std::span<const uint32_t> normals, uint32_t width, uint32_t height) {
    if (width == 0 || height == 0 || normals.size() < size_t(width) * height) {
        return {};
    }
    uint32_t w = std::max(width / 2, 1u), h = std::max(height / 2, 1u);
    std::vector<uint32_t> out(size_t(w) * h);
    for (uint32_t y = 0; y < h; y++) {
        for (uint32_t x = 0; x < w; x++) {
            float sx = 0.0f, sy = 0.0f;
            for (uint32_t i = 0; i < 4; i++) {
                uint32_t from_x = std::min(x * 2 + (i & 1), width - 1), from_y = std::min(y * 2 + (i >> 1), height - 1);
                uint32_t c = normals[size_t(from_y) * width + from_x];
                float z = std::max(float((c >> 16) & 0xFF) / 255.0f, 1.0f / 255.0f);
                sx += (float(c & 0xFF) - 128.0f) / 127.0f / z;
                sy += (float((c >> 8) & 0xFF) - 128.0f) / 127.0f / z;
            }
            out[size_t(y) * w + x] = encode(sx / 4.0f, sy / 4.0f);
        }
    }
    return out;
}

} // namespace scn
