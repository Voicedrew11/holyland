#!/usr/bin/env python3
"""The player menu's pictures (port/ui/art/*.png, white on clear) as the alpha masks the game carries
(port/ui/res/*.alpha), so the game needs no PNG decoder: "KF4A", then the width and the height as
little-endian 32-bit numbers, then a byte of alpha for each pixel, rows top to bottom. The menu's sheet
colours them (image-color). Run after changing a picture (tools/ui_ornaments.py draws the ornaments); the masks are
committed. Needs Pillow.

Pictures in their own colours (the Language row's flags) become colour pictures (port/ui/res/*.rgba): "KF4C", the
width and the height likewise, then premultiplied RGBA for each pixel, rows top to bottom. The flags' PNGs are
rendered from their SVGs (Wikimedia Commons, public domain): magick -background none -density 300
RSVG:flag_us.svg -resize x480 flag_us.png"""
import struct
import sys
from pathlib import Path

from PIL import Image

# (picture in port/ui/art/, mask in port/ui/res/, width in pixels). A width crops the picture to what is drawn and
# scales it to that width; None keeps the picture as drawn. About 3 pixels a dp, so sharp up to 4K.
MASKS = [
    ("holyland.png", "logo.alpha", 720),  # the sidebar's logo, about 230 dp wide
    ("corner_tl.png", "corner_tl.alpha", None),
    ("corner_tr.png", "corner_tr.alpha", None),
    ("corner_bl.png", "corner_bl.alpha", None),
    ("corner_br.png", "corner_br.alpha", None),
    ("soft_box.png", "soft_box.alpha", None),
]

# (picture in port/ui/art/, colour picture in port/ui/res/, height in pixels): scaled to that height, about 3 pixels a dp
COLOURS = [
    ("flag_us.png", "flag_us.rgba", 48),  # the Language row's flags, 16 dp tall: English on the North American disc
    ("flag_uk.png", "flag_uk.rgba", 48),  # English on the European disc
    ("flag_fr.png", "flag_fr.rgba", 48),
    ("flag_de.png", "flag_de.rgba", 48),
    ("flag_it.png", "flag_it.rgba", 48),
    ("flag_es.png", "flag_es.rgba", 48),
    ("flag_jp.png", "flag_jp.rgba", 48),
]


def make_colour(source: Path, target: Path, height: int) -> bool:
    picture = Image.open(source).convert("RGBA")
    width = round(picture.width * height / picture.height)
    picture = picture.resize((width, height), Image.Resampling.LANCZOS)
    texels = bytearray()
    for r, g, b, a in picture.get_flattened_data():  # (premultiplied, as the menu blends)
        texels += bytes(((r * a + 127) // 255, (g * a + 127) // 255, (b * a + 127) // 255, a))
    target.write_bytes(b"KF4C" + struct.pack("<II", width, height) + bytes(texels))
    print(f"{target}: {width} x {height}")
    return True


def make_mask(source: Path, target: Path, width: int | None) -> bool:
    alpha = Image.open(source).convert("RGBA").getchannel("A")
    if width is not None:
        box = alpha.getbbox()
        if box is None:
            print(f"{source}: nothing drawn", file=sys.stderr)
            return False
        alpha = alpha.crop(box)
        height = round(alpha.height * width / alpha.width)
        alpha = alpha.resize((width, height), Image.Resampling.LANCZOS)
    target.write_bytes(b"KF4A" + struct.pack("<II", alpha.width, alpha.height) + alpha.tobytes())
    print(f"{target}: {alpha.width} x {alpha.height}")
    return True


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    ok = all([make_mask(root / "port/ui/art" / picture, root / "port/ui/res" / mask, width)
              for picture, mask, width in MASKS] +
             [make_colour(root / "port/ui/art" / picture, root / "port/ui/res" / colour, height)
              for picture, colour, height in COLOURS])
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
