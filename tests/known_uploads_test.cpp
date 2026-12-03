// Texture uploads known by where they come from (port/gs/shared/known_uploads.h): the same GIF streams fed to one front
// end as they are and to another through KnownUploads::rewrite must make the same events, uploads byte for byte (a
// known block's as image_upload_known, the others as image_upload); every block named must be there when met, and
// every block let go forgotten. Streams of upload packets at a few "EE addresses", their bytes sometimes changed,
// with small packets, transfers wanting fewer or more bytes than one tag carries, other writes between, and a small
// cap so blocks are let go; then random ones. Run it under ASan and UBSan.
#include "known_uploads.h"
#include "pcr_gif.h"

#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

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

std::string hex(uint64_t v) {
    char s[24];
    std::snprintf(s, sizeof(s), "%" PRIx64, v);
    return s;
}

uint64_t fnv(std::span<const uint8_t> bytes) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (uint8_t b : bytes) {
        h = (h ^ b) * 0x100000001b3ull;
    }
    return h;
}

// The events that matter here as text (a known block's upload as a complete one), and the known ones counted
class Recorder : public GifEvents {
public:
    std::vector<std::string> log;
    uint64_t known = 0;

    void register_written(uint32_t address, uint64_t, uint64_t value) override {
        log.push_back("reg " + hex(address) + " " + hex(value));
    }
    void texture_written(uint32_t, uint64_t, uint64_t) override {}
    void primitive(const GifPrimitive &) override { log.push_back("prim"); }
    void image_upload(const TransferRegisters &t, std::span<const uint8_t> bytes, UploadEnd end) override {
        log.push_back(upload_text(t, bytes, end));
    }
    void image_upload_known(const TransferRegisters &t, std::span<const uint8_t> bytes, uint32_t) override {
        known++;
        log.push_back(upload_text(t, bytes, UploadEnd::complete));
    }
    void local_copy(const TransferRegisters &) override { log.push_back("copy"); }
    void local_to_host(const TransferRegisters &) override { log.push_back("read"); }
    void native_draw(uint64_t) override {}
    void upload_again(uint64_t) override {}
    void frame_mark(uint64_t) override {}
    void widescreen(uint64_t) override {}
    void gs_sync(uint32_t, uint64_t) override {}
    void kick_numbered(const GifVertex &, uint32_t) override {}

private:
    static std::string upload_text(const TransferRegisters &t, std::span<const uint8_t> bytes, UploadEnd end) {
        return "upload " + hex(t.bitbltbuf) + " " + hex(t.trxpos) + " " + hex(t.trxreg) +
               (end == UploadEnd::complete ? " complete " : " cut ") + hex(bytes.size()) + " " + hex(fnv(bytes));
    }
};

struct Packet {
    std::vector<uint8_t> bytes;

    void qword(uint64_t low, uint64_t high) {
        uint8_t q[16];
        std::memcpy(q, &low, 8);
        std::memcpy(q + 8, &high, 8);
        bytes.insert(bytes.end(), q, q + 16);
    }
    void tag(uint32_t nloop, uint32_t flg, uint32_t nreg, uint64_t regs, bool eop) {
        qword(uint64_t(nloop & 0x7FFF) | uint64_t(eop) << 15 | uint64_t(flg) << 58 | uint64_t(nreg & 15) << 60, regs);
    }
    void writes(std::initializer_list<std::pair<uint32_t, uint64_t>> list, bool eop) {
        tag(uint32_t(list.size()), 0, 1, 0xE, eop);
        for (auto [a, v] : list) {
            qword(v, a);
        }
    }
    // An IMAGE tag (FLG 2, or 3) of these bytes, whole qwords
    void image(std::span<const uint8_t> data, bool eop, uint32_t flg = 2) {
        tag(uint32_t(data.size() / 16), flg, 0, 0, eop);
        bytes.insert(bytes.end(), data.begin(), data.end());
    }
};

uint64_t bitbltbuf(uint32_t dbp, uint32_t dbw, uint32_t dpsm) {
    return uint64_t(dbp) << 32 | uint64_t(dbw) << 48 | uint64_t(dpsm) << 56;
}

uint64_t trxreg(uint32_t w, uint32_t h) {
    return uint64_t(w) | uint64_t(h) << 32;
}

// The IMAGE tags whose data is whole in a feed (as gs.c's read_gif notes them): the feed starts at a tag
std::vector<PcrImageRun> image_runs(std::span<const uint8_t> feed) {
    std::vector<PcrImageRun> runs;
    const size_t qwords = feed.size() / 16;
    size_t i = 0;
    while (i < qwords) {
        uint64_t low;
        std::memcpy(&low, feed.data() + i * 16, 8);
        const uint32_t nloop = uint32_t(low & 0x7FFF), flg = uint32_t(low >> 58) & 3;
        const uint32_t nreg = uint32_t(low >> 60) == 0 ? 16 : uint32_t(low >> 60);
        const size_t data = flg >= 2 ? nloop : flg == 1 ? (size_t(nloop) * nreg + 1) / 2 : size_t(nloop) * nreg;
        if (flg >= 2 && nloop != 0 && nloop <= qwords - i - 1) {
            runs.push_back({uint32_t(i), nloop, int((low >> 15) & 1)});
        }
        i += 1 + data;
    }
    return runs;
}

// Two front ends: the stream as it comes, and through KnownUploads
struct Pair {
    Recorder plain_events, named_events;
    GifFrontEnd plain{plain_events}, named{named_events};
    KnownBlocks blocks;
    KnownUploads uploads;

    explicit Pair(size_t cap, uint32_t min_qwords = 2) : uploads(blocks, cap, min_qwords) {
        named.use_known_blocks(&blocks);
    }
    // A feed read from EE RAM at ee_address
    void feed_from_ee(int path, std::span<const uint8_t> feed, uint32_t ee_address) {
        plain.feed(path, feed);
        const std::vector<PcrImageRun> runs = image_runs(feed);
        named.feed(path, uploads.rewrite(feed, ee_address, runs));
    }
    // A feed from elsewhere (a copy, VU1's memory): as it is to both
    void feed(int path, std::span<const uint8_t> feed) {
        plain.feed(path, feed);
        named.feed(path, feed);
    }
    bool same() const { return plain_events.log == named_events.log && named.unknown_blocks() == 0; }
};

std::vector<uint8_t> pattern(size_t bytes, uint32_t seed) {
    std::vector<uint8_t> v(bytes);
    std::mt19937 rng(seed);
    for (uint8_t &b : v) {
        b = uint8_t(rng());
    }
    return v;
}

// A texture table's upload packet as the game builds it (Texture_BuildPacket): the transfer's writes, then IMAGE
Packet upload_packet(uint64_t bbb, uint64_t reg, std::span<const uint8_t> data, bool eop = true) {
    Packet p;
    p.writes({{gs_reg::bitbltbuf, bbb}, {gs_reg::trxpos, 0}, {gs_reg::trxreg, reg}, {gs_reg::trxdir, 0}}, false);
    p.image(data, eop);
    return p;
}

// ---- The cases -----------------------------------------------------------------------------------------------------

void test_named_again() {
    Pair pair(size_t(1) << 20);
    const std::vector<uint8_t> a = pattern(64 * 16, 1), b = pattern(16 * 16, 2);
    // 32 x 8 of PSMCT32 (exactly a's bytes) and 8 x 8 (b's), sent each "frame" from the same places
    for (int frame = 0; frame < 3; frame++) {
        pair.feed_from_ee(2, upload_packet(bitbltbuf(100, 1, 0), trxreg(32, 8), a).bytes, 0x100000);
        pair.feed_from_ee(2, upload_packet(bitbltbuf(200, 1, 0), trxreg(8, 8), b).bytes, 0x200000);
    }
    CHECK(pair.same());
    CHECK(pair.named_events.known == 6);
    CHECK(pair.uploads.counts().added == 2 && pair.uploads.counts().named == 6);
    CHECK(pair.blocks.count() == 2);
}

void test_changed_bytes() {
    Pair pair(size_t(1) << 20);
    std::vector<uint8_t> a = pattern(64 * 16, 1);
    pair.feed_from_ee(2, upload_packet(bitbltbuf(100, 1, 0), trxreg(32, 8), a).bytes, 0x100000);
    a[500] ^= 1; // (the game's memory there written: a new block, the old one forgotten)
    pair.feed_from_ee(2, upload_packet(bitbltbuf(100, 1, 0), trxreg(32, 8), a).bytes, 0x100000);
    pair.feed_from_ee(2, upload_packet(bitbltbuf(100, 1, 0), trxreg(32, 8), a).bytes, 0x100000);
    CHECK(pair.same());
    CHECK(pair.uploads.counts().added == 2 && pair.uploads.counts().changed == 1 && pair.uploads.counts().forgotten == 1);
    CHECK(pair.blocks.count() == 1); // (the forget met by the renderer's front end)
}

void test_moved_destination() {
    // TextureTable_SetBasePointers moves a packet's BITBLTBUF, not its IMAGE data: the same block, another place
    Pair pair(size_t(1) << 20);
    const std::vector<uint8_t> a = pattern(64 * 16, 3);
    pair.feed_from_ee(2, upload_packet(bitbltbuf(100, 1, 0), trxreg(32, 8), a).bytes, 0x100000);
    pair.feed_from_ee(2, upload_packet(bitbltbuf(300, 1, 0), trxreg(32, 8), a).bytes, 0x100000);
    CHECK(pair.same());
    CHECK(pair.uploads.counts().added == 1 && pair.named_events.known == 2);
}

void test_partial_transfers() {
    Pair pair(size_t(1) << 20);
    const std::vector<uint8_t> a = pattern(8 * 16, 4), b = pattern(8 * 16, 5);
    // a transfer wanting less than the tag carries (the rest dropped), and one wanting more (two tags: the second
    // block named where the transfer has bytes already is IMAGE data as any other)
    pair.feed_from_ee(2, upload_packet(bitbltbuf(0, 1, 0), trxreg(5, 3), a).bytes, 0x1000);
    Packet two = upload_packet(bitbltbuf(0, 1, 0), trxreg(16, 4), a, false);
    two.image(b, true);
    pair.feed_from_ee(2, two.bytes, 0x2000);
    // a transfer whose first bytes came by HWREG, then a block
    Packet hw;
    hw.writes({{gs_reg::bitbltbuf, bitbltbuf(0, 1, 0)}, {gs_reg::trxreg, trxreg(4, 9)}, {gs_reg::trxdir, 0},
               {gs_reg::hwreg, 0x1122334455667788ull}},
              false);
    hw.image(a, true);
    pair.feed_from_ee(2, hw.bytes, 0x3000);
    // no transfer begun: a block's data dropped; FLG 3; a run too small to name (min 2 qwords)
    Packet none;
    none.image(a, true, 3);
    pair.feed_from_ee(3, none.bytes, 0x4000);
    pair.feed_from_ee(2, upload_packet(bitbltbuf(0, 1, 0), trxreg(4, 1), std::span(a).first(16)).bytes, 0x5000);
    CHECK(pair.same());
    CHECK(pair.named_events.known == 1);
    CHECK(pair.uploads.counts().named == 5);
}

void test_split_feed() {
    // An IMAGE tag whose data runs past the feed is left as it comes; so is a feed not from EE RAM
    Pair pair(size_t(1) << 20);
    const std::vector<uint8_t> a = pattern(64 * 16, 6);
    const Packet p = upload_packet(bitbltbuf(100, 1, 0), trxreg(32, 8), a);
    const std::span<const uint8_t> whole(p.bytes);
    pair.feed_from_ee(2, whole.first(16 * 20), 0x100000);
    pair.feed_from_ee(2, whole.subspan(16 * 20), 0x100000 + 16 * 20);
    pair.feed(2, whole);
    CHECK(pair.same());
    CHECK(pair.uploads.counts().named == 0);
}

void test_cap() {
    // Blocks let go least recently named first, past the cap; their forgets met after the names
    Pair pair(64 * 16 * 3);
    std::vector<std::vector<uint8_t>> data;
    for (uint32_t k = 0; k < 6; k++) {
        data.push_back(pattern(64 * 16, 10 + k));
    }
    for (int round = 0; round < 3; round++) {
        for (uint32_t k = 0; k < 6; k++) {
            pair.feed_from_ee(2, upload_packet(bitbltbuf(100 * k, 1, 0), trxreg(32, 8), data[k]).bytes,
                              0x100000 * (k + 1));
        }
    }
    CHECK(pair.same());
    CHECK(pair.uploads.counts().kept_bytes <= 64 * 16 * 3);
    CHECK(pair.blocks.count() == 3);
    CHECK(pair.uploads.counts().forgotten == pair.uploads.counts().added - 3);
}

void test_random_streams() {
    std::mt19937 rng(77);
    for (int run = 0; run < 200; run++) {
        Pair pair(size_t(rng() % 8 + 1) * 1024, 1 + rng() % 4);
        std::vector<std::vector<uint8_t>> places(5);
        for (auto &p : places) {
            p = pattern(16 * (1 + rng() % 40), rng());
        }
        for (int feed = 0; feed < 60; feed++) {
            const uint32_t k = rng() % 5;
            if (rng() % 6 == 0) {
                places[k][rng() % places[k].size()] ^= uint8_t(1 + rng() % 255);
            }
            const uint32_t psm = rng() % 3 == 0 ? 0x14 : rng() % 2 ? 0x13 : 0;
            Packet p;
            const int uploads = 1 + int(rng() % 3);
            for (int u = 0; u < uploads; u++) {
                const uint32_t w = 1 + rng() % 32, h = 1 + rng() % 16;
                p.writes({{gs_reg::bitbltbuf, bitbltbuf(rng() % 2000, 1, psm)}, {gs_reg::trxreg, trxreg(w, h)},
                          {gs_reg::trxdir, rng() % 8 ? 0u : 2u}},
                         false);
                p.image(places[(k + u) % 5], u + 1 == uploads);
            }
            const int path = 2 + int(rng() % 2);
            if (rng() % 5 == 0) {
                pair.feed(path, p.bytes);
            } else {
                pair.feed_from_ee(path, p.bytes, 0x10000 * ((k + 1) % 5));
            }
        }
        CHECK(pair.same());
        if (!pair.same()) {
            std::printf("  random run %d\n", run);
            return;
        }
    }
}

} // namespace

int main() {
    test_named_again();
    test_changed_bytes();
    test_moved_destination();
    test_partial_transfers();
    test_split_feed();
    test_cap();
    test_random_streams();
    if (failures) {
        std::printf("known_uploads: %d failed\n", failures);
        return 1;
    }
    std::printf("known_uploads: all passed\n");
    return 0;
}
