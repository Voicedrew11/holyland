/* Texture uploads known by where they come from, for the PC and scene renderers.

   The game sends most of its textures again every frame: each slot's texture table is a list of DMA REF tags to
   upload packets built once when the table was loaded (decomp's gfx/texture_table.c), so a frame's uploads are the
   same few MB of the game's memory, sent again. Without this the renderer is handed every byte of them each frame
   (copied into its inbox, gathered by the GIF front end, hashed and compared by the texture store to find the
   upload it already has).

   Here the DMA thread (kf4-dma, gs.c) recognises them instead. An IMAGE tag whose data is whole in a feed that comes
   straight from EE RAM is a block, found by its EE address and size; its bytes are compared with the copy kept from
   when it was first sent. A block not met before, or whose bytes changed, is kept (copied once) under a new id in
   KnownBlocks, which both threads share. Either way the renderer's feed (and only the renderer's: paraLLEl-GS, GS
   captures and frame_interp.c's replays get the game's bytes) has the IMAGE tag and its data replaced by one A+D
   write of the port's register 0x7A naming the block. The GIF front end (pcr_gif.h) reads the block's bytes as the
   IMAGE data would have been, and tells the renderer which block they are (image_upload_known), so the texture store
   can make the upload again from what it kept (TextureStore::upload_known) without hashing or comparing.

   Exact: a block is named only when its bytes are byte for byte the kept copy; ids are never reused. A block the DMA
   thread lets go (its EE bytes changed, or the kept copies are past their cap) is forgotten in the stream, after the
   writes that named it, by the same register; the renderer's thread then drops it from KnownBlocks. KF4_KNOWN_UPLOADS=0
   turns it off.

   Usable from C (gs.c: the PcrImageRun type and the pcr_known_uploads_* calls); the classes are C++. */
#ifndef PORT_GS_SHARED_KNOWN_UPLOADS_H
#define PORT_GS_SHARED_KNOWN_UPLOADS_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* One IMAGE tag (FLG 2 or 3) whose data is whole in a feed: the tag's qword in the feed, its NLOOP (the data's
   qwords, after the tag) and its EOP */
typedef struct PcrImageRun {
    uint32_t tag_qword;
    uint32_t qwords;
    int eop;
} PcrImageRun;

/* The port's register a block is named or forgotten by (port/include/port/host.h's PORT_GS_REG_KNOWN_UPLOAD), and its
   value: the block's id in bits 0-31, bit 32 set to forget it */
#define PCR_KNOWN_UPLOAD_REG 0x7Au
#define PCR_KNOWN_UPLOAD_FORGET (1ull << 32)

#ifdef __cplusplus
extern "C" {
#endif

/* (kf4-dma) The feed as the renderer is to have it (KnownUploads::rewrite on the process's own), *out_bytes its size:
   the feed itself when nothing in it was named. feed is a whole number of qwords; ee_address is the EE RAM address its
   first byte was read from (the bytes may be a copy of it: the widescreen's squeeze changes no IMAGE data). Valid until
   the next call. */
const void *pcr_known_uploads_rewrite(const void *feed, size_t bytes, uint32_t ee_address, const PcrImageRun *runs,
                                      size_t run_count, size_t *out_bytes);
/* The counts (KnownUploads::counts) as a line, for --stats */
void pcr_known_uploads_print(FILE *out);

#ifdef __cplusplus
}

#include <cstdint>
#include <memory>
#include <mutex>
#include <span>
#include <unordered_map>
#include <vector>

namespace pcr {

// The blocks named in the renderer's feed, by id: added by kf4-dma before the feed naming them is sent, read and
// forgotten by the renderer's thread as its front end meets those writes. Thread-safe.
class KnownBlocks {
public:
    using Bytes = std::shared_ptr<const std::vector<uint8_t>>;

    void add(uint32_t id, Bytes bytes);
    // nullptr: no such block (never added, or forgotten)
    Bytes find(uint32_t id) const;
    void forget(uint32_t id);
    size_t count() const;

private:
    mutable std::mutex lock_;
    std::unordered_map<uint32_t, Bytes> blocks_;
};

// The process's own (the DMA thread's KnownUploads and the renderer's front end share it)
KnownBlocks &process_known_blocks();

struct KnownUploadsCounts {
    uint64_t named = 0;       // IMAGE tags replaced by a block's name
    uint64_t named_bytes = 0; // ... the IMAGE data the renderer was not sent
    uint64_t added = 0;       // blocks kept (first met, or met with other bytes)
    uint64_t changed = 0;     // ... of them, met again at an address with other bytes than its block's
    uint64_t forgotten = 0;   // blocks let go
    uint64_t kept_bytes = 0;  // the blocks kept now
};

// (one thread: kf4-dma) The feeds from EE RAM rewritten for the renderer: every IMAGE tag of at least min_qwords
// replaced by an A+D tag (the same EOP) writing PCR_KNOWN_UPLOAD_REG with the block's id, and after it the ids of the
// blocks let go since the last named. A block is the IMAGE data at one EE address and of one size; its bytes are
// kept, and named again while the data there is the same bytes; other bytes there are a new block (the old one let
// go). The least recently named are let go past kept_bytes_cap.
class KnownUploads {
public:
    explicit KnownUploads(KnownBlocks &blocks, size_t kept_bytes_cap = size_t(128) << 20, uint32_t min_qwords = 8);

    // feed: whole qwords; runs: its IMAGE tags whose data is whole in it, in order. The feed itself when no run was
    // named, else the rewritten feed (held until the next call)
    std::span<const uint8_t> rewrite(std::span<const uint8_t> feed, uint32_t ee_address,
                                     std::span<const PcrImageRun> runs);

    const KnownUploadsCounts &counts() const { return counts_; }

private:
    struct Block {
        uint32_t id = 0;
        KnownBlocks::Bytes bytes;
        uint64_t last_named = 0;
    };
    // The block for data at address: found again, or added (the old one at address let go)
    uint32_t name(uint64_t key, std::span<const uint8_t> data);
    void let_go_past_cap(uint64_t keep_key);

    KnownBlocks &blocks_;
    size_t cap_;
    uint32_t min_qwords_;
    std::unordered_map<uint64_t, Block> by_place_; // (key: the EE address << 32 | the qwords)
    std::vector<uint32_t> forgets_;                // (let go, not yet written into the feed)
    std::vector<uint8_t> out_;
    uint32_t next_id_ = 1;
    uint64_t serial_ = 0;
    KnownUploadsCounts counts_;
};

} // namespace pcr
#endif /* __cplusplus */

#endif /* PORT_GS_SHARED_KNOWN_UPLOADS_H */
