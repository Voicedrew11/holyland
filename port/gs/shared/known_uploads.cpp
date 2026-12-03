// Texture uploads known by where they come from (known_uploads.h).
#include "known_uploads.h"

#include <cstdlib>
#include <cstring>

namespace pcr {

namespace {

// A GIF tag's low half: NLOOP, EOP, FLG 0 (PACKED), NREG 1; its high half: REGS, one A+D
uint64_t ad_tag_low(uint32_t nloop, bool eop) {
    return uint64_t(nloop & 0x7FFF) | (eop ? uint64_t(1) << 15 : 0) | uint64_t(1) << 60;
}
constexpr uint64_t ad_tag_high = 0xE;

void put_qword(std::vector<uint8_t> &out, uint64_t low, uint64_t high) {
    const size_t at = out.size();
    out.resize(at + 16);
    std::memcpy(out.data() + at, &low, 8);
    std::memcpy(out.data() + at + 8, &high, 8);
}

} // namespace

void KnownBlocks::add(uint32_t id, Bytes bytes) {
    std::lock_guard<std::mutex> hold(lock_);
    blocks_[id] = std::move(bytes);
}

KnownBlocks::Bytes KnownBlocks::find(uint32_t id) const {
    std::lock_guard<std::mutex> hold(lock_);
    auto found = blocks_.find(id);
    return found == blocks_.end() ? nullptr : found->second;
}

void KnownBlocks::forget(uint32_t id) {
    std::lock_guard<std::mutex> hold(lock_);
    blocks_.erase(id);
}

size_t KnownBlocks::count() const {
    std::lock_guard<std::mutex> hold(lock_);
    return blocks_.size();
}

KnownBlocks &process_known_blocks() {
    static KnownBlocks blocks;
    return blocks;
}

KnownUploads::KnownUploads(KnownBlocks &blocks, size_t kept_bytes_cap, uint32_t min_qwords)
    : blocks_(blocks), cap_(kept_bytes_cap), min_qwords_(min_qwords) {}

std::span<const uint8_t> KnownUploads::rewrite(std::span<const uint8_t> feed, uint32_t ee_address,
                                               std::span<const PcrImageRun> runs) {
    const size_t qwords = feed.size() / 16;
    size_t copied_to = 0; // (the feed's qwords already in out_)
    bool named_any = false;
    for (const PcrImageRun &run : runs) {
        const size_t data_at = size_t(run.tag_qword) + 1;
        if (run.qwords < min_qwords_ || data_at < copied_to || data_at + run.qwords > qwords) {
            continue; // (too small to be worth a block, or not whole in the feed: as it came)
        }
        if (!named_any) {
            out_.clear();
            named_any = true;
        }
        const std::span<const uint8_t> data = feed.subspan(data_at * 16, size_t(run.qwords) * 16);
        const uint64_t key = uint64_t(ee_address + uint32_t(data_at * 16)) << 32 | run.qwords;
        const uint32_t id = name(key, data);
        out_.insert(out_.end(), feed.begin() + std::ptrdiff_t(copied_to * 16),
                    feed.begin() + std::ptrdiff_t(size_t(run.tag_qword) * 16));
        put_qword(out_, ad_tag_low(uint32_t(1 + forgets_.size()), run.eop != 0), ad_tag_high);
        put_qword(out_, id, PCR_KNOWN_UPLOAD_REG);
        for (uint32_t forgotten : forgets_) {
            put_qword(out_, uint64_t(forgotten) | PCR_KNOWN_UPLOAD_FORGET, PCR_KNOWN_UPLOAD_REG);
        }
        forgets_.clear();
        copied_to = data_at + run.qwords;
        counts_.named++;
        counts_.named_bytes += data.size();
    }
    if (!named_any) {
        return feed;
    }
    out_.insert(out_.end(), feed.begin() + std::ptrdiff_t(copied_to * 16), feed.begin() + std::ptrdiff_t(qwords * 16));
    return out_;
}

uint32_t KnownUploads::name(uint64_t key, std::span<const uint8_t> data) {
    serial_++;
    auto found = by_place_.find(key);
    if (found != by_place_.end()) {
        Block &b = found->second;
        if (std::memcmp(b.bytes->data(), data.data(), data.size()) == 0) {
            b.last_named = serial_;
            return b.id;
        }
        counts_.changed++;
        forgets_.push_back(b.id);
        counts_.forgotten++;
        counts_.kept_bytes -= b.bytes->size();
        by_place_.erase(found);
    }
    Block b;
    b.id = next_id_++;
    b.bytes = std::make_shared<const std::vector<uint8_t>>(data.begin(), data.end());
    b.last_named = serial_;
    // (added before any feed names it: the renderer's thread finds it as it meets the name)
    blocks_.add(b.id, b.bytes);
    counts_.added++;
    counts_.kept_bytes += data.size();
    const uint32_t id = b.id;
    by_place_.emplace(key, std::move(b));
    let_go_past_cap(key);
    return id;
}

// The least recently named blocks let go while the kept bytes are past the cap (never keep_key's, just named)
void KnownUploads::let_go_past_cap(uint64_t keep_key) {
    while (counts_.kept_bytes > cap_ && by_place_.size() > 1) {
        auto oldest = by_place_.end();
        for (auto it = by_place_.begin(); it != by_place_.end(); ++it) {
            if (it->first != keep_key && (oldest == by_place_.end() || it->second.last_named < oldest->second.last_named)) {
                oldest = it;
            }
        }
        forgets_.push_back(oldest->second.id);
        counts_.forgotten++;
        counts_.kept_bytes -= oldest->second.bytes->size();
        by_place_.erase(oldest);
    }
}

} // namespace pcr

namespace {

pcr::KnownUploads &process_known_uploads() {
    static pcr::KnownUploads uploads(pcr::process_known_blocks());
    return uploads;
}

} // namespace

extern "C" const void *pcr_known_uploads_rewrite(const void *feed, size_t bytes, uint32_t ee_address,
                                                 const PcrImageRun *runs, size_t run_count, size_t *out_bytes) {
    const std::span<const uint8_t> out = process_known_uploads().rewrite(
        std::span<const uint8_t>(static_cast<const uint8_t *>(feed), bytes), ee_address,
        std::span<const PcrImageRun>(runs, run_count));
    *out_bytes = out.size();
    return out.data();
}

extern "C" void pcr_known_uploads_print(FILE *out) {
    const pcr::KnownUploadsCounts &c = process_known_uploads().counts();
    fprintf(out,
            "[stats] known uploads: %llu named (%.1f MB not sent), %llu blocks kept (%llu changed), %llu let go, "
            "%.1f MB kept\n",
            (unsigned long long)c.named, double(c.named_bytes) / 1e6, (unsigned long long)c.added,
            (unsigned long long)c.changed, (unsigned long long)c.forgotten, double(c.kept_bytes) / 1e6);
}
