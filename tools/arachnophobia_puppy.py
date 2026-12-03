#!/usr/bin/env python3
"""The picture Arachnophobia mode draws in a spider's place (game/arachnophobia.h): game/arachnophobia_puppy.png as
the C table game/arachnophobia_puppy.inc, a 256 x 256 picture of colour indices (PSMT8, the spiders' own pictures'
format) and its 256 colours.

  python3 tools/arachnophobia_puppy.py [--png game/arachnophobia_puppy.png] [--out game/arachnophobia_puppy.inc]
                                       [--trim SOURCE.png]

--trim first cuts SOURCE down to what is not transparent (a few pixels' margin) and writes it as --png.

The picture is fitted into the square at its full height (or width), centred; what is left of the square is clear.
Index 0 is clear (alpha 0); a pixel at least half opaque is one of the other 255 colours, opaque (the GS's 0x80), and
the rest are clear, so the picture's edge is cut sharp where the game's alpha test draws it.
Needs Pillow.
"""

import argparse
import os

from PIL import Image

SIDE = 256
MARGIN = 4  # --trim's margin, in the source's pixels
SEEN = 24   # --trim: a pixel with less alpha than this is the background's haze
OPAQUE = 128

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def trim(source, png):
    image = Image.open(source).convert("RGBA")
    box = image.getchannel("A").point(lambda v: 255 if v >= SEEN else 0).getbbox()
    if box is None:
        raise SystemExit("%s: nothing in it is opaque" % source)
    box = (max(box[0] - MARGIN, 0), max(box[1] - MARGIN, 0),
           min(box[2] + MARGIN, image.width), min(box[3] + MARGIN, image.height))
    image.crop(box).save(png, optimize=True)


def square(png):
    """The picture fitted into SIDE x SIDE, and its box there (x0, y0, x1, y1)"""
    image = Image.open(png).convert("RGBA")
    scale = SIDE / max(image.width, image.height)
    width, height = max(1, round(image.width * scale)), max(1, round(image.height * scale))
    fitted = image.resize((width, height), Image.LANCZOS)
    out = Image.new("RGBA", (SIDE, SIDE), (0, 0, 0, 0))
    x0, y0 = (SIDE - width) // 2, (SIDE - height) // 2
    out.paste(fitted, (x0, y0))
    return out, (x0, y0, x0 + width, y0 + height)


def indexed(image):
    """(texels, colours): index 0 clear, the opaque pixels in 255 colours"""
    rgb = image.convert("RGB")
    alpha = image.getchannel("A")
    palette = rgb.quantize(colors=255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    colours = [(0, 0, 0, 0)]
    flat = palette.getpalette()[:255 * 3]
    for i in range(255):
        r, g, b = flat[i * 3:i * 3 + 3] if i * 3 + 2 < len(flat) else (0, 0, 0)
        colours.append((r, g, b, 0x80))
    texels = bytearray(SIDE * SIDE)
    indices = palette.tobytes()
    alphas = alpha.tobytes()
    for i in range(SIDE * SIDE):
        texels[i] = indices[i] + 1 if alphas[i] >= OPAQUE else 0
    return texels, colours


def write(out, texels, colours, box):
    lines = [
        "/* arachnophobia_puppy.inc: made by tools/arachnophobia_puppy.py from game/arachnophobia_puppy.png (do not",
        "   edit): the picture drawn in a spider's place, %d x %d colour indices (0 clear) and their colours (R, G, B and" % (SIDE, SIDE),
        "   the GS's alpha), and the box the picture fills in the square. Included by game/arachnophobia.c. */",
        "#define PUPPY_SIDE %d" % SIDE,
        "static const PuppyBox puppy_box = {%d, %d, %d, %d};" % box,
        "static const uint8_t puppy_colours[256 * 4] = {",
    ]
    for i in range(0, 256, 8):
        lines.append("    " + " ".join("%d, %d, %d, %d," % c for c in colours[i:i + 8]))
    lines.append("};")
    lines.append("static const uint8_t puppy_texels[%d * %d] = {" % (SIDE, SIDE))
    for i in range(0, len(texels), 32):
        lines.append("    " + ",".join(str(v) for v in texels[i:i + 32]) + ",")
    lines.append("};")
    with open(out, "w") as f:
        f.write("\n".join(lines) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--png", default=os.path.join(ROOT, "game", "arachnophobia_puppy.png"))
    parser.add_argument("--out", default=os.path.join(ROOT, "game", "arachnophobia_puppy.inc"))
    parser.add_argument("--trim", metavar="SOURCE")
    args = parser.parse_args()
    if args.trim:
        trim(args.trim, args.png)
    image, box = square(args.png)
    texels, colours = indexed(image)
    write(args.out, texels, colours, box)
    print("%s: %d x %d in a %d square at %s" % (args.out, box[2] - box[0], box[3] - box[1], SIDE, box[:2]))


if __name__ == "__main__":
    main()
