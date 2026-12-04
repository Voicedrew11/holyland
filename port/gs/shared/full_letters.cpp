// The Japanese disc's letters drawn again (full_letters.h).
#include "full_letters.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>

#include "zstd.h"

// full_letters.zst as the build carries it (cmake/binary_array.cmake)
extern const unsigned char full_letters_zst[];
extern const size_t full_letters_zst_size;

namespace pcr::full_letters {
namespace {

constexpr size_t header_size = 16; // ("KF4F", the count, the cell's width and height)
constexpr uint32_t count_max = 65536;
constexpr size_t unpacked_max = 64u << 20;
constexpr size_t letter_bytes = size_t(cell_width) * cell_height / 4; // (two bits a texel)

uint32_t little_endian(const uint8_t *bytes) {
    return uint32_t(bytes[0]) | uint32_t(bytes[1]) << 8 | uint32_t(bytes[2]) << 16 | uint32_t(bytes[3]) << 24;
}

struct Letters {
    std::vector<uint8_t> data; // (full_letters.zst unpacked: empty when it did not unpack)
    uint32_t count = 0;

    uint32_t character(uint32_t n) const {
        return little_endian(data.data() + header_size + size_t(n) * 4);
    }
    const uint8_t *levels(uint32_t n) const {
        return data.data() + header_size + size_t(count) * 4 + size_t(n) * letter_bytes;
    }
};

Letters unpacked() {
    Letters letters;
    unsigned long long size = ZSTD_getFrameContentSize(full_letters_zst, full_letters_zst_size);
    if (size == ZSTD_CONTENTSIZE_UNKNOWN || size == ZSTD_CONTENTSIZE_ERROR || size < header_size ||
        size > unpacked_max) {
        std::fprintf(stderr, "[font] full_letters.zst is not whole: the Japanese letters are left as the disc has them\n");
        return letters;
    }
    std::vector<uint8_t> data(static_cast<size_t>(size));
    size_t got = ZSTD_decompress(data.data(), data.size(), full_letters_zst, full_letters_zst_size);
    if (ZSTD_isError(got) || got != data.size() || std::memcmp(data.data(), "KF4F", 4) != 0 ||
        little_endian(data.data() + 8) != cell_width || little_endian(data.data() + 12) != cell_height) {
        std::fprintf(stderr, "[font] full_letters.zst did not unpack: the Japanese letters are left as the disc has them\n");
        return letters;
    }
    uint32_t count = little_endian(data.data() + 4);
    if (count > count_max || data.size() != header_size + size_t(count) * (4 + letter_bytes)) {
        std::fprintf(stderr, "[font] full_letters.zst's size is not its letters': the Japanese letters are left as the disc has them\n");
        return letters;
    }
    letters.data = std::move(data);
    letters.count = count;
    return letters;
}

const Letters &letters() {
    static const Letters once = unpacked();
    return once;
}

} // namespace

bool coverage(char32_t c, std::span<uint8_t> out) {
    if (out.size() != size_t(cell_width) * cell_height) {
        return false;
    }
    const Letters &all = letters();
    // (the characters rise: the first not below c)
    uint32_t lo = 0, hi = all.count;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        if (all.character(mid) < uint32_t(c)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo == all.count || all.character(lo) != uint32_t(c)) {
        return false;
    }
    const uint8_t *levels = all.levels(lo);
    for (size_t i = 0; i < out.size(); i++) {
        out[i] = uint8_t(((levels[i / 4] >> (2 * (i % 4))) & 3u) * 85u);
    }
    return true;
}

} // namespace pcr::full_letters
