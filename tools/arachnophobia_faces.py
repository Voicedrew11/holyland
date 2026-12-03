#!/usr/bin/env python3
"""The smiling faces of Arachnophobia mode (game/arachnophobia.h): for each spider the texels of its head's picture that
draw a smiley on its face, as the C table game/arachnophobia_faces.inc.

  python3 tools/arachnophobia_faces.py --disc DISC [--out game/arachnophobia_faces.inc] [--preview DIR]

The head is the model's part 3 (chr/cNNNN.chr: the ModelFile's parts, each a list of data blocks of VIF codes whose
UNPACKs fill VU1 for program 0x280: per batch an A+D packet at TOP+0xA0 with TEX0_1, and at TOP+0 the strip's GIF tag,
the second pass's, then four quadwords a vertex: position, normal (its w the ADC bit), ST, colour). Its triangles are
drawn from in front (looking along +z, the head's front at its least z) into a picture where each pixel keeps the
texel it shows; the smiley's pixels there ink their texels (a texel mostly outside it is left white: the heads show
some texels in more than one place). Or the smiley is drawn on a rectangle of the picture itself (SPIDERS below). The
heads mirror their texture coordinates left and right, so a symmetric face comes out whole.

The table holds no game data: only which texels of the spider's own picture to paint black, as runs. --preview writes
each head drawn white with its face, from in front, to check the result without playing.
"""

import argparse
import math
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from map_tour import Disc  # noqa: E402

HEAD_PART = 3
VIEW = 600  # the front view's pixels a side
INKED_SHARE = 0.6  # a texel is inked when this share of its pixels in the front view are the smiley's
PICTURE_TBP = 0x3540  # the first picture's base pointer (the Spider's, the Blue Spider's and the Giant Spider's)

# Each spider's model and its smiley: the eyes' centres and radius, the smile's centre, radius, thickness and arc (its
# angles, 90 straight down), all in a box 0 to 1 across and down. The box is either
# - "front": around the head as seen from in front, the smiley's pixels inking the texels they show; or
# - "picture": a rectangle of the picture (x, y, width, height), the right half of the face when "mirrored" (its first
#   column the face's middle, which the head's texture coordinates mirror for the left half).
# The Spider's head shows its face's texels again on its chin, so its face is drawn on the picture, where its four eyes
# are; the Blue Spider's (and the Giant Spider's, the same head) has its face in pieces on the picture, so it is drawn
# from in front, the eyes over the eye bumps' gap and the smile under them, above the mouth.
SPIDERS = [
    {"name": "spider", "model": 6, "picture": (0, 200, 30, 52), "mirrored": True,
     "eyes": [(0.31, 0.34), (0.69, 0.34)], "eye_radius": 0.1,
     "smile": (0.5, 0.42), "smile_radius": 0.31, "smile_width": 0.1, "smile_arc": (23, 157)},
    {"name": "blue_spider", "model": 151, "front": True,
     "eyes": [(0.38, 0.36), (0.62, 0.36)], "eye_radius": 0.045,
     "smile": (0.5, 0.2), "smile_radius": 0.28, "smile_width": 0.045, "smile_arc": (60, 120)},
    {"name": "giant_spider", "model": 7, "front": True,
     "eyes": [(0.38, 0.36), (0.62, 0.36)], "eye_radius": 0.045,
     "smile": (0.5, 0.2), "smile_radius": 0.28, "smile_width": 0.045, "smile_arc": (60, 120)},
]


# ---- The model's head --------------------------------------------------------------------------------------------
def unpacks(data, at, qwords):
    """The UNPACKs of a data block's VIF codes: (VU address, vn, vl, count, bytes)"""
    end = at + qwords * 16
    sizes = {(3, 0): 16, (2, 0): 12, (1, 0): 8, (0, 0): 4, (3, 1): 8, (2, 1): 6, (1, 1): 4, (3, 3): 2}
    found = []
    while at < end:
        code = struct.unpack_from("<I", data, at)[0]
        cmd = (code >> 24) & 0x7F
        at += 4
        if cmd & 0x60 == 0x60:
            vn, vl = (cmd >> 2) & 3, cmd & 3
            count = (code >> 16) & 0xFF or 256
            size = sizes.get((vn, vl))
            if size is None:
                sys.exit("arachnophobia_faces: an UNPACK this tool does not read (vn %d vl %d)" % (vn, vl))
            length = count * size
            found.append((code & 0x3FF, vn, vl, count, data[at:at + length]))
            at += (length + 3) // 4 * 4
        elif cmd in (0x50, 0x51):  # DIRECT, DIRECTHL: their data from the next quadword
            at = (at + 15) // 16 * 16 + (code & 0xFFFF) * 16
        elif cmd in (0x30, 0x31):  # STROW, STCOL
            at += 16
        elif cmd == 0x20:  # STMASK
            at += 4
    return found


def head_triangles(chr_data):
    """The head's triangles on the first picture: three (position, (s, t)) each"""
    model = struct.unpack_from("<I", chr_data, 4)[0]
    part_count = struct.unpack_from("<H", chr_data, model + 4)[0]
    if part_count <= HEAD_PART:
        sys.exit("arachnophobia_faces: a model of %d parts" % part_count)
    offset, blocks = struct.unpack_from("<iH", chr_data, model + 0x210 + HEAD_PART * 16)
    at = model + offset
    triangles = []
    for _ in range(blocks):
        qwords = struct.unpack_from("<I", chr_data, at)[0] & 0xFFFF
        tbp = None
        for address, vn, vl, count, payload in unpacks(chr_data, at + 16, qwords):
            if (vn, vl) != (3, 0):
                continue
            if address == 0xA0:  # the batch's A+D packet: its TEX0_1
                for q in range(1, count):
                    value, register = struct.unpack_from("<QQ", payload, q * 16)
                    if register & 0xFF == 0x06:
                        tbp = value & 0x3FFF
                continue
            if address != 0 or count < 6 or tbp != PICTURE_TBP:
                continue
            strip = []
            for k in range((count - 2) // 4):
                o = (2 + 4 * k) * 16
                position = struct.unpack_from("<3f", payload, o)
                adc = struct.unpack_from("<I", payload, o + 28)[0] & 0x8000
                st = struct.unpack_from("<2f", payload, o + 32)
                strip.append((position, st, adc))
            for k in range(2, len(strip)):
                corners = strip[k - 2:k + 1]
                if strip[k][2] or not all(0.0 <= c[1][0] <= 1.0 and 0.0 <= c[1][1] <= 1.0 for c in corners):
                    continue
                triangles.append([(c[0], c[1]) for c in corners])
        at += (qwords + 1) * 16
    return triangles


def front_view(triangles):
    """Each pixel of the front view: the texel it shows (x, y on the 256 x 256 picture), or None"""
    xs = [p[0] for t in triangles for p, _ in t]
    ys = [p[1] for t in triangles for p, _ in t]
    left, top = min(xs), min(ys)
    scale = (VIEW - 1) / max(max(xs) - left, max(ys) - top)
    depth = [[math.inf] * VIEW for _ in range(VIEW)]
    texel = [[None] * VIEW for _ in range(VIEW)]
    for t in triangles:
        pts = [((p[0] - left) * scale, (p[1] - top) * scale, p[2]) for p, _ in t]
        (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) = pts
        area = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
        if abs(area) < 1e-9:
            continue
        for y in range(max(0, int(min(y0, y1, y2))), min(VIEW - 1, int(max(y0, y1, y2))) + 1):
            for x in range(max(0, int(min(x0, x1, x2))), min(VIEW - 1, int(max(x0, x1, x2))) + 1):
                a = ((y1 - y2) * (x - x2) + (x2 - x1) * (y - y2)) / area
                b = ((y2 - y0) * (x - x2) + (x0 - x2) * (y - y2)) / area
                c = 1.0 - a - b
                if a < 0 or b < 0 or c < 0:
                    continue
                z = a * z0 + b * z1 + c * z2
                if z < depth[y][x]:
                    depth[y][x] = z
                    s = a * t[0][1][0] + b * t[1][1][0] + c * t[2][1][0]
                    u = a * t[0][1][1] + b * t[1][1][1] + c * t[2][1][1]
                    texel[y][x] = (min(255, int(s * 256)), min(255, int(u * 256)))
    return texel


# ---- The face ------------------------------------------------------------------------------------------------------
def smiley(spider, fx, fy):
    """Whether the smiley is black at (fx, fy) of the head's front box"""
    r = spider["eye_radius"]
    if any((fx - ex) ** 2 + (fy - ey) ** 2 <= r * r for ex, ey in spider["eyes"]):
        return True
    sx, sy = spider["smile"]
    dx, dy = fx - sx, fy - sy
    distance = math.hypot(dx, dy)
    if abs(distance - spider["smile_radius"]) > spider["smile_width"] / 2:
        return False
    angle = math.degrees(math.atan2(dy, dx))  # y down: 90 is straight below
    low, high = spider["smile_arc"]
    return low <= angle <= high


def front_texels(spider, texel):
    """The texels the smiley inks: those whose pixels in the front view are mostly the smiley's (a texel the head shows
    in two places, one in the smiley and one not, is left white)"""
    head = [(x, y) for y in range(VIEW) for x in range(VIEW) if texel[y][x] is not None]
    left, right = min(x for x, _ in head), max(x for x, _ in head)
    top, bottom = min(y for _, y in head), max(y for _, y in head)
    shown = {}
    black = {}
    for x, y in head:
        t = texel[y][x]
        shown[t] = shown.get(t, 0) + 1
        if smiley(spider, (x - left) / (right - left), (y - top) / (bottom - top)):
            black[t] = black.get(t, 0) + 1
    return {t for t, n in black.items() if n >= INKED_SHARE * shown[t]}


def picture_texels(spider):
    """The texels of the smiley drawn on the picture's rectangle"""
    x0, y0, width, height = spider["picture"]
    inked = set()
    for row in range(height):
        for column in range(width):
            across = (column + 0.5) / width
            fx = 0.5 + across / 2 if spider.get("mirrored") else across
            if smiley(spider, fx, (row + 0.5) / height) and 0 <= x0 + column < 256 and 0 <= y0 + row < 256:
                inked.add((x0 + column, y0 + row))
    return inked


def runs(texels):
    """The texels as runs along rows: (row, first column, length)"""
    found = []
    for row in sorted({y for _, y in texels}):
        columns = sorted(x for x, y in texels if y == row)
        start = previous = columns[0]
        for column in columns[1:] + [None]:
            if column is not None and column == previous + 1:
                previous = column
                continue
            found.append((row, start, previous - start + 1))
            if column is not None:
                start = previous = column
    return found


def preview(texel, inked, path):
    from PIL import Image

    picture = Image.new("RGB", (VIEW, VIEW), (40, 40, 60))
    pixels = picture.load()
    for y in range(VIEW):
        for x in range(VIEW):
            if texel[y][x] is not None:
                pixels[x, y] = (10, 10, 10) if texel[y][x] in inked else (225, 225, 225)
    picture.save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--disc", required=True, help="the game's disc: an ISO or a folder")
    parser.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "game",
                                                      "arachnophobia_faces.inc"))
    parser.add_argument("--preview", help="a folder for each head's picture, drawn from in front")
    args = parser.parse_args()

    disc = Disc(args.disc)
    lines = ["/* arachnophobia_faces.inc: made by tools/arachnophobia_faces.py from the disc's heads (do not edit): each",
             "   spider's smiling face, the texels of its first picture to paint black, as runs (row, first column,",
             "   length). Included by game/arachnophobia.c. */"]
    for spider in SPIDERS:
        texel = front_view(head_triangles(disc.read("chr/c%04d.chr" % spider["model"])))
        inked = front_texels(spider, texel) if spider.get("front") else picture_texels(spider)
        if args.preview:
            os.makedirs(args.preview, exist_ok=True)
            preview(texel, inked, os.path.join(args.preview, "%s.png" % spider["name"]))
        lines.append("static const SkinRun face_%s[] = {" % spider["name"])
        row_runs = runs(inked)
        for i in range(0, len(row_runs), 6):
            lines.append("    " + " ".join("{%d, %d, %d}," % r for r in row_runs[i:i + 6]))
        lines.append("};")
        print("%s: %d texels in %d runs" % (spider["name"], len(inked), len(row_runs)))
    with open(args.out, "w") as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
