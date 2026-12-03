// The PC renderer's GIF front end (docs/port/PC_RENDERER.md):
// the GIF packets of PATH1, 2 and 3 taken as the GS takes them, and turned into events for the renderer. It keeps
// the GS's register file and the GIF's tag state, and nothing else: no VRAM, no drawing.
//
// Its parts are the GIF's tags, the register writes, the vertex queue and the image transfers, with what the
// packets do to the GS's state only. (The renderer does the drawing.)
//
// The events, in the order the packets make them (GifEvents below). At each, registers() is the register file as
// the write left it (the write's own value stored first), so the renderer reads FRAME, ZBUF, TEST, ALPHA, TEX0 ...
// there when it needs them.
// - register_written: a register of the file changed (old and new value). Not for the vertex registers (RGBAQ, ST,
//   UV, FOG: they come in the primitives' vertices), nor TEX0 (its own event), nor the kicks (XYZ*), which the file
//   does not keep.
// - texture_written: TEX0_1 or TEX0_2 written, or TEX2_1 or TEX2_2 (which write TEX0's PSM and CLUT fields only),
//   each time, changed or not: the renderer loads the CLUT then. With the TEX0 that results and TEXCLUT then.
//   MIPTBP1 is made from it first when TEX1's MTBA says so (as the GS does).
// - primitive: a primitive finished by a drawing kick (XYZ2 or XYZF2, or PACKED XYZ with ADC clear). Strips and
//   fans come as their triangles, one event each, the vertices in the GS's queue order; a line strip as its lines.
//   A kick by XYZ3 or XYZF3 (PACKED: ADC set) moves the queue on as the GS does but draws nothing. A PRIM write
//   empties the queue. PRIM type 7 draws nothing.
// - image_upload: a host-to-local transfer (TRXDIR 0) whose bytes have all come (IMAGE data or HWREG writes, over
//   any number of packets and feeds): the pixels' bytes, w * h * bits rounded up to a byte, and no more. A new
//   TRXDIR before then gives what had come, UploadEnd::cut_short. A transfer of no pixels (TRXREG's width or
//   height 0) or of a format that is not one gives nothing, and its data is dropped (as the GS does).
// - local_copy (TRXDIR 2), local_to_host (TRXDIR 1): with the transfer's registers as TRXDIR found them.
// - native_draw (0x7B), upload_again (0x7C), frame_mark (0x7D), widescreen (0x7E): the port's own registers. A
//   native draw's handler may write the registers its batches kick (write()).
// - image_upload_known: as image_upload, for a transfer whose bytes all came from one block of known_uploads.h at
//   once (the port's register 0x7A, written by the DMA thread in an IMAGE tag's place, names it: its bytes are the
//   IMAGE data's). A block named where the transfer has bytes already, or past them, is IMAGE data as any other. The
//   same register forgets a block (KnownBlocks::forget) once the writes naming it are met.
// - gs_sync: SIGNAL, FINISH, LABEL (not kept in the file, as the GS does not keep them).
// - kick_numbered: in a picture between's walk (number_kicks), each vertex kick of the packets fed, numbered.
// TEXFLUSH and NOP (0x0F) make no event.
//
// Packets may come split, at qword boundaries, over any number of feeds; each path keeps its own tag. Bytes past
// the last whole qword of a feed are not read. A tag whose NLOOP runs past the data waits for the next feed.
// Not thread-safe: one thread feeds it (the one the renderer's GS work runs on), and an event must not feed it
// again.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace pcr {

class KnownBlocks;

// The GS's register addresses the front end treats on their own, and those the renderer reads at a draw
namespace gs_reg {
constexpr uint32_t prim = 0x00, rgbaq = 0x01, st = 0x02, uv = 0x03, xyzf2 = 0x04, xyz2 = 0x05, tex0_1 = 0x06,
                   tex0_2 = 0x07, clamp_1 = 0x08, clamp_2 = 0x09, fog = 0x0A, xyzf3 = 0x0C, xyz3 = 0x0D,
                   tex1_1 = 0x14, tex1_2 = 0x15, tex2_1 = 0x16, tex2_2 = 0x17, xyoffset_1 = 0x18,
                   xyoffset_2 = 0x19, prmodecont = 0x1A, prmode = 0x1B, texclut = 0x1C, scanmsk = 0x22,
                   miptbp1_1 = 0x34, miptbp1_2 = 0x35, miptbp2_1 = 0x36, miptbp2_2 = 0x37, texa = 0x3B,
                   fogcol = 0x3D, texflush = 0x3F, scissor_1 = 0x40, scissor_2 = 0x41, alpha_1 = 0x42,
                   alpha_2 = 0x43, dimx = 0x44, dthe = 0x45, colclamp = 0x46, test_1 = 0x47, test_2 = 0x48,
                   pabe = 0x49, fba_1 = 0x4A, fba_2 = 0x4B, frame_1 = 0x4C, frame_2 = 0x4D, zbuf_1 = 0x4E,
                   zbuf_2 = 0x4F, bitbltbuf = 0x50, trxpos = 0x51, trxreg = 0x52, trxdir = 0x53, hwreg = 0x54,
                   signal = 0x60, finish = 0x61, label = 0x62;
// the port's own (port/include/port/host.h's PORT_GS_REG_*)
constexpr uint32_t known_upload = 0x7A, native_draw = 0x7B, upload_again = 0x7C, frame_mark = 0x7D, widescreen = 0x7E;
} // namespace gs_reg

// The GS's registers: all 256 addresses as written (PRIM's 11 bits only), and the GIF's Q, which a PACKED ST
// sets, a PACKED RGBAQ takes into RGBAQ, and every tag sets back to 1.0
struct GsRegisterFile {
    std::array<uint64_t, 256> reg{};
    uint32_t internal_q = 0x3F800000u; // (a float's bits)
    bool operator==(const GsRegisterFile &) const = default;
};

// A GS capture's KF4GS_GS_REGS record (port/include/port/gs_capture_format.h: Kf4GsReg's, by GS address) of a register
// file: every address and the Q (KF4GS_REG_INTERNAL_Q)
std::vector<uint8_t> capture_registers(const GsRegisterFile &file);
// Such a record's registers set over file (an address it does not hold left as it is; the CLUT addresses passed over:
// the CLUT buffer is not in a capture). False, file unchanged, when the record is not whole entries.
bool take_capture_registers(std::span<const uint8_t> record, GsRegisterFile &file);

// A kick not numbered (gsn.h's GSN_IM_NONE): outside a picture between's walk, or not of the packets fed
constexpr uint32_t no_kick = 0xFFFFFFFFu;
// (a frame walked once) The first number of a native draw's kicks numbered (GifFrontEnd::number_native_kicks): far
// above any frame's packets' kicks, made the frame's kicks' count on when the frame's own walk is made its pictures'
// (pcr_canvas.h's as_picture_walk, Between::adopt_live_kicks)
constexpr uint32_t native_kick_base = 0x40000000u;

// A vertex: what the GS latched at its kick
struct GifVertex {
    uint16_t x = 0, y = 0; // XYZ's X and Y: 12.4 fixed, as written (XYOFFSET not taken off)
    uint32_t z = 0;        // 24 bits from XYZF, 32 from XYZ
    uint32_t rgba = 0;     // RGBAQ's R, G, B, A (R in the low byte)
    float q = 1.0f;        // RGBAQ's Q
    float s = 0.0f, t = 0.0f;
    uint16_t u = 0, v = 0; // UV: 10.4 fixed (14 bits)
    uint8_t fog = 0;       // XYZF's F, or FOG's when the kick was XYZ
    // (a picture between's walk, GifFrontEnd::number_kicks) the kick's number, and the kick in whose stretch ST, RGBAQ,
    // RGBAQ's Q (a PACKED RGBAQ's, from the PACKED ST before it) and UV were last written (no_kick: before the walk,
    // or Q by an A+D RGBAQ): what frame_interp.c's GsnInterpMoves of those kicks change (the GIF front end's kick)
    uint32_t kick = no_kick;
    uint32_t st_owner = no_kick, rgba_owner = no_kick, q_owner = no_kick, uv_owner = no_kick;
    bool operator==(const GifVertex &) const = default;
};

enum class PrimitiveShape : uint8_t { point, line, triangle, sprite };

struct GifPrimitive {
    PrimitiveShape shape = PrimitiveShape::point;
    // PRIM's 11 bits in effect: PRIM's type, and its attributes (IIP, TME, FGE, ABE, AA1, FST, CTXT, FIX) or, when
    // PRMODECONT's AC is 0, PRMODE's. The type stays the one written (4 for a strip's triangle, 5 for a fan's).
    uint32_t prim = 0;
    uint32_t vertex_count = 0; // 1, 2, 3 or 2 (a sprite's two corners)
    std::array<GifVertex, 3> vertices{};
};

// BITBLTBUF, TRXPOS and TRXREG as a transfer began with them
struct TransferRegisters {
    uint64_t bitbltbuf = 0, trxpos = 0, trxreg = 0;
    bool operator==(const TransferRegisters &) const = default;
};

enum class UploadEnd : uint8_t { complete, cut_short };

// What the renderer is told (the order and meaning: the top of this file)
class GifEvents {
public:
    virtual ~GifEvents() = default;
    virtual void register_written(uint32_t address, uint64_t old_value, uint64_t new_value) = 0;
    virtual void texture_written(uint32_t context, uint64_t tex0, uint64_t texclut) = 0; // context 0 or 1
    virtual void primitive(const GifPrimitive &primitive) = 0;
    // (bytes are valid during the call only)
    virtual void image_upload(const TransferRegisters &transfer, std::span<const uint8_t> bytes, UploadEnd end) = 0;
    // (bytes are the block's: valid during the call only) A transfer's bytes all from one block (known_uploads.h)
    virtual void image_upload_known(const TransferRegisters &transfer, std::span<const uint8_t> bytes, uint32_t block) {
        (void)block;
        image_upload(transfer, bytes, UploadEnd::complete);
    }
    virtual void local_copy(const TransferRegisters &transfer) = 0;
    virtual void local_to_host(const TransferRegisters &transfer) = 0;
    virtual void native_draw(uint64_t value) = 0;
    virtual void upload_again(uint64_t value) = 0;
    virtual void frame_mark(uint64_t value) = 0;
    virtual void widescreen(uint64_t value) = 0;
    virtual void gs_sync(uint32_t address, uint64_t value) = 0; // SIGNAL, FINISH or LABEL
    // (a picture between's walk, GifFrontEnd::number_kicks) a numbered kick, before the primitive it finishes, with PRIM
    // in effect then
    virtual void kick_numbered(const GifVertex &vertex, uint32_t prim) = 0;
};

class GifFrontEnd {
private:
    enum class TagMode : uint8_t { packed, reglist, image };
    struct PathTag {
        TagMode mode = TagMode::packed;
        uint32_t qwords_left = 0;  // of the tag's data; 0: the next qword is a tag
        uint32_t dwords_left = 0;  // REGLIST: of the tag's registers (the last qword may be half used)
        uint32_t register_count = 16;
        uint32_t next_register = 0;
        uint64_t registers = 0;    // the tag's REGS: 4 bits a register
        bool operator==(const PathTag &) const = default;
    };
    struct PendingUpload {
        TransferRegisters transfer;
        size_t expected_bytes = 0;
        std::vector<uint8_t> bytes;
        bool operator==(const PendingUpload &) const = default;
    };

public:
    static constexpr int path_count = 4; // PATH1, 2 and 3 by their numbers (0 is taken too)

    explicit GifFrontEnd(GifEvents &events);

    // A path's bytes, as many whole qwords as there are; a path out of 0..3 is ignored
    void feed(int path, std::span<const uint8_t> bytes);

    const GsRegisterFile &registers() const { return file_; }

    // Where the blocks the port's register 0x7A names are (known_uploads.h): the process's own in the renderers; none
    // (the default) drops such writes, counted
    void use_known_blocks(KnownBlocks *blocks) { known_ = blocks; }
    // Writes of 0x7A that named a block not there (none should: kf4-dma adds a block before naming it)
    uint64_t unknown_blocks() const { return unknown_blocks_; }

    // A register written as an A+D write is, with its events: what a native draw's batch kicks (pcr_native.h). Not
    // during a feed's event but native_draw's.
    void write(uint32_t address, uint64_t value) { write_register(address, value); }

    // A PACKED tag's PRE met (PRIM written, Q set to 1), then its data's qwords by their register descriptors: what a
    // native draw of a GIF packet built on the CPU writes (the weapon's trail, pcr_native.h). As write(): not during a
    // feed's event but native_draw's.
    void write_packed_tag(uint64_t prim) {
        write_register(gs_reg::prim, prim & 0x7FF);
        file_.internal_q = 0x3F800000u;
    }
    // (a PACKED tag without PRE: Q set to 1 only)
    void write_packed_tag_no_pre() { file_.internal_q = 0x3F800000u; }
    void write_packed_qword(uint32_t descriptor, uint64_t low, uint64_t high) { write_packed(descriptor, low, high); }

    // PRIM's 11 bits in effect (GifPrimitive::prim's: PRMODE's attributes when PRMODECONT's AC is 0)
    uint32_t prim_in_effect() const;

    // A picture between's walk of the frame's packets (pcr_between.h): from here every vertex kick fed (XYZ2, XYZF2,
    // XYZ3, XYZF3; PACKED, A+D or REGLIST) is numbered from 0, as frame_interp.c numbers the kicks of the packets it
    // hands over; a native draw's own writes (write(), write_packed_qword()) are not. Until stop_numbering. Also the
    // frame's own walk when it is kept (pcr.cpp's Intake). The vertices still queued lose their numbers.
    void number_kicks();
    void stop_numbering();
    uint32_t kicks_numbered() const { return kicks_; }
    // While kicks are numbered: a native draw's own kicks numbered from first on (native_kick_base and up), each the
    // owner of its own RGBAQ and UV (in the frame's own walk kept, the weapon's trail and the screen passes that move:
    // pcr_native.cpp's draw_gs_strip and walk_pass_by_kicks, whose pictures between move them by these kicks), until
    // stop_native_kicks; the next number they would take
    void number_native_kicks(uint32_t first) { native_kick_ = first; }
    void stop_native_kicks() { native_kick_ = no_kick; }
    uint32_t native_kick_next() const { return native_kick_; }

    // A state loaded: its register file taken, every path between packets, no vertex queued, no transfer begun
    void restore(const GsRegisterFile &file);

    // Everything the front end carries from one feed to the next: the register file, each path's tag, the vertex
    // queue, a transfer begun. Two equal states: the same packets fed make the same events.
    struct State {
        GsRegisterFile file;
        std::array<PathTag, path_count> paths{};
        std::array<GifVertex, 3> queue{};
        uint32_t queued = 0;
        std::optional<PendingUpload> upload;
        bool operator==(const State &) const = default;
    };
    State state() const;
    void set_state(const State &state); // (restore(file) stays for save states)

private:
    void read_tag(PathTag &tag, uint64_t low, uint64_t high);
    void write_packed(uint32_t descriptor, uint64_t low, uint64_t high);
    void write_reglist(PathTag &tag, uint64_t low, uint64_t high);
    void write_register(uint32_t address, uint64_t value);
    void store(uint32_t address, uint64_t value);
    void write_prim(uint64_t value);
    void write_tex0(uint32_t context, uint64_t value);
    void make_mip_addresses(uint32_t context);
    void kick(uint32_t address, uint64_t value);
    GifVertex latch_vertex(uint32_t address, uint64_t value) const;
    void emit(PrimitiveShape shape, uint32_t prim, uint32_t vertex_count);
    void begin_transfer(uint32_t direction);
    void cut_upload_short();
    void image_data(std::span<const uint8_t> bytes);
    void known_upload(uint64_t value);

    GifEvents &events_;
    GsRegisterFile file_;
    std::array<PathTag, path_count> paths_{};
    std::array<GifVertex, 3> queue_{}; // the GS's vertex queue
    uint32_t queued_ = 0;
    std::optional<PendingUpload> upload_;
    // the kicks' numbers (number_kicks): on, whether the write is the packets' (not a native draw's), the next number,
    // and the stretches the vertex registers were written in
    bool numbering_ = false, feeding_ = false;
    uint32_t kicks_ = 0;
    uint32_t native_kick_ = no_kick; // (number_native_kicks)
    KnownBlocks *known_ = nullptr;
    uint64_t unknown_blocks_ = 0;
    uint32_t st_src_ = no_kick, rgba_src_ = no_kick, q_src_ = no_kick, rgba_q_src_ = no_kick, uv_src_ = no_kick;
};

} // namespace pcr
