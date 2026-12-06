#!/usr/bin/env python3
"""Compiles the PC renderer's shaders (port/gs/pc/shaders/) to SPIR-V and writes them into port/gs/pc/pcr_shaders.h.
and the scene renderer's into scn_shaders.h. Neither file is committed: the build runs this (CMakeLists.txt), and
packaging/payload.sh makes them for a release's source.

    python tools/build_shaders.py [--glslang PATH] [--define NAME ...] [--pc-out FILE] [--scene-out FILE]

--define adds a define to every shader (macOS: PCR_MOLTENVK, docs/port/MACOS.md). --pc-out and --scene-out say where
the two files are written (without them: beside the sources, ignored by git).

glslang is Khronos' glslangValidator (or `glslang`): from the Vulkan SDK, a distribution's glslang
package, or built from third_party/parallel-gs/Granite/third_party/glslang. Without --glslang it is
looked for as $GLSLANG, then on the PATH.
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PC_SHADERS = os.path.join(ROOT, "port", "gs", "pc", "shaders")
PC_OUT = os.path.join(ROOT, "port", "gs", "pc", "pcr_shaders.h")
# the native draws' VU1 maths, shared with the PC renderer's shaders
SHARED = os.path.join(ROOT, "port", "render", "shaders")
# SMAA's reference implementation (third_party/smaa/SMAA.hlsl), included by pcr_smaa.h
SMAA = os.path.join(ROOT, "third_party", "smaa")
# shaders made again with PCR_EXACT_Z (pcr_common.h's exact Z: the GS's whole Z at each pixel, where the GPU has
# depth clamp and 64-bit integers), as <name>_xz and <name>_rec_xz. (The native draws' vertex shaders read their planes
# from the plane pass, pcr_planes_*.comp, which needs 64-bit integers itself and is made with it alone.)
EXACT_Z = ["pcr_prim.frag", "pcr_prim_early.frag", "pcr_prim.vert"]
# shaders made a second time with PCR_RECORDS (pcr_common.h: a draw's fields from a record of the picture's, the
# kept walks' runs drawn indirect), as <name>_rec
# the exact Z fragment shaders made again with PCR_DEPTH_RULE (pcr_prim.h's depth rule: the depth tested in the
# shader, against its own copy in the critical section), as <name>_xz_dr
DEPTH_RULE = ["pcr_prim.frag", "pcr_prim_early.frag"]
RECORDS = ["pcr_prim.vert", "pcr_nd000.vert", "pcr_nd280.vert", "pcr_nd700.vert", "pcr_ndripple.vert",
           "pcr_prim.frag", "pcr_prim_early.frag"]


def find_glslang(given):
    for candidate in (given, os.environ.get("GLSLANG"), "glslangValidator", "glslang"):
        if candidate and (os.path.isfile(candidate) or shutil.which(candidate)):
            return candidate
    sys.exit("no glslang: pass --glslang PATH or set GLSLANG")


# The scene renderer's (port/gs/scene/shaders/, written into port/gs/scene/scn_shaders.h): its own, and the PC renderer's
# built again for it, (source, symbol, defines) each
SCENE_SHADERS = os.path.join(ROOT, "port", "gs", "scene", "shaders")
SCENE_OUT = os.path.join(ROOT, "port", "gs", "scene", "scn_shaders.h")
SCENE_AGAIN = [
    # (DATE's shadows drawn where their triangle came first: pcr_prim.h's SCN_FIRST_DRAW)
    (os.path.join(PC_SHADERS, "pcr_prim.frag"), "scn_prim_first_frag", ["-DSCN_FIRST_DRAW"]),
    # (the PC renderer's shaders and these two reading a draw's fields from the scene's records, PCR_RECORDS:
    # scn_draw.cpp's records; PCR_DRAWS_APART, each record a draw of its own, no merged runs: pcr_common.h)
    (os.path.join(PC_SHADERS, "pcr_prim.frag"), "scn_prim_first_frag_rec",
     ["-DSCN_FIRST_DRAW", "-DPCR_RECORDS", "-DPCR_DRAWS_APART"]),
    (os.path.join(SCENE_SHADERS, "scn_first_draw.frag"), "scn_first_draw_frag_rec", ["-DPCR_RECORDS", "-DPCR_DRAWS_APART"]),
] + [(os.path.join(PC_SHADERS, name), "scn_" + name.replace(".", "_") + "_rec", ["-DPCR_RECORDS", "-DPCR_DRAWS_APART"])
     for name in ["pcr_prim.vert", "pcr_nd000.vert", "pcr_nd280.vert", "pcr_nd700.vert", "pcr_ndripple.vert",
                  "pcr_prim.frag", "pcr_prim_early.frag"]] + [
    # (slice 3d: program 0x280's first pass with its sphere pass in it, one draw: pcr_prim.h's SCN_FUSE_280)
    (os.path.join(PC_SHADERS, name), "scn_" + name.replace(".", "_") + "_fuse",
     ["-DPCR_RECORDS", "-DPCR_DRAWS_APART", "-DSCN_FUSE_280"]) for name in ["pcr_nd280.vert", "pcr_prim_early.frag"]] + [
    # (each vertex of 0x000's and 0x280's draws worked out once, scn_place_*.comp: port/render/shaders/scn_placed.h)
    (os.path.join(PC_SHADERS, name), "scn_" + name.replace(".", "_") + "_placed",
     ["-DPCR_RECORDS", "-DPCR_DRAWS_APART", "-DSCN_PLACED"]) for name in ["pcr_nd000.vert", "pcr_nd280.vert"]] + [
    # (developers' bound, KF4_SCN_ND_EMPTY: the native draws of 0x000 and 0x280 with no maths)
    (os.path.join(PC_SHADERS, name), "scn_" + name.replace(".", "_") + "_empty",
     ["-DPCR_RECORDS", "-DPCR_DRAWS_APART", "-DSCN_ND_EMPTY"]) for name in ["pcr_nd000.vert", "pcr_nd280.vert"]]
# (normal maps, scn_bump.h: the world's placed draws and the fragment shaders they are drawn with)
SCENE_AGAIN += [(os.path.join(PC_SHADERS, name), "scn_" + name.replace(".", "_") + "_bump",
                 ["-DPCR_RECORDS", "-DPCR_DRAWS_APART", "-DSCN_BUMP"] + more)
                for name, more in [("pcr_nd000.vert", ["-DSCN_PLACED"]), ("pcr_prim.frag", []),
                                   ("pcr_prim_early.frag", [])]]
# (the scene renderer's exact Z, pcr_common.h's: each of those but the bound again with PCR_EXACT_Z, as <symbol>_xz; the
# placed native draws work out their triangles' planes in the vertex stage, pcr_nd000.vert's scn_corner)
SCENE_AGAIN += [(path, symbol + "_xz", defines + ["-DPCR_EXACT_Z"]) for path, symbol, defines in SCENE_AGAIN
                if not symbol.endswith("_empty")]
# (the scene renderer never traces a pixel: its shaders without the trace, writing no memory, pcr_prim.h's SCN_NO_TRACE)
SCENE_AGAIN = [(path, symbol, defines + ["-DSCN_NO_TRACE"]) for path, symbol, defines in SCENE_AGAIN]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--glslang")
    parser.add_argument("--define", action="append", default=[])
    parser.add_argument("--pc-out", default=PC_OUT)
    parser.add_argument("--scene-out", default=SCENE_OUT)
    args = parser.parse_args()
    glslang = find_glslang(args.glslang)
    extra = ["-D" + d for d in args.define]
    build(glslang, PC_SHADERS, args.pc_out, "pcr_spv_", "The PC renderer's shaders", "port/gs/pc/shaders/", extra=extra)
    build(glslang, SCENE_SHADERS, args.scene_out, "scn_spv_", "The scene renderer's shaders", "port/gs/scene/shaders/",
          again=SCENE_AGAIN, includes=[PC_SHADERS], extra=extra)


def build(glslang, folder, target, prefix, what, where, again=(), includes=(), extra=()):
    sources = sorted(f for f in os.listdir(folder) if f.endswith((".vert", ".frag", ".comp")))
    lines = [
        "/* %s as SPIR-V, made by tools/build_shaders.py from %s." % (what, where),
        "   Generated: edit the shaders and run the script again. */",
        "#pragma once",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
    ]
    with tempfile.TemporaryDirectory() as tmp:
        made = [(name, name.replace(".", "_"), []) for name in sources]
        made += [(path, symbol, defines) for path, symbol, defines in again]
        made += [(name, name.replace(".", "_") + "_rec", ["-DPCR_RECORDS"]) for name in sources if name in RECORDS]
        made += [(name, symbol + "_xz", defines + ["-DPCR_EXACT_Z"]) for name, symbol, defines in list(made)
                 if name in EXACT_Z]
        exact = [(name, symbol, defines) for name, symbol, defines in made if symbol.endswith("_xz")]
        made += [(name, symbol + "_dr", defines + ["-DPCR_DEPTH_RULE"]) for name, symbol, defines in exact
                 if name in DEPTH_RULE]
        # (DATE's set-up marking the depth rule's copy: pcr_date.frag's PCR_DATE_MARK)
        made += [(name, symbol + "_mark", defines + ["-DPCR_DATE_MARK"]) for name, symbol, defines in list(made)
                 if name == "pcr_date.frag" and symbol.endswith("_frag")]
        for name, symbol, defines in made:
            out = os.path.join(tmp, symbol + ".spv")
            if name.endswith(".vert"):
                defines = defines + ["-DPCR_STAGE_VERTEX"]
            cmd = [glslang, "-V", "--target-env", "vulkan1.1", "-I" + folder] + ["-I" + i for i in includes] + [
                "-I" + SHARED, "-I" + SMAA] + defines + list(extra) + ["-o", out, os.path.join(folder, name)]
            result = subprocess.run(cmd, capture_output=True, text=True)
            if result.returncode != 0:
                sys.exit("%s failed:\n%s%s" % (symbol, result.stdout, result.stderr))
            data = open(out, "rb").read()
            words = [int.from_bytes(data[i:i + 4], "little") for i in range(0, len(data), 4)]
            lines.append("static const uint32_t %s%s[%d] = {" % (prefix, symbol, len(words)))
            for i in range(0, len(words), 8):
                lines.append("    " + ", ".join("0x%08x" % w for w in words[i:i + 8]) + ",")
            lines.append("};")
            lines.append("")
    with open(target, "w", newline="\n") as f:
        f.write("\n".join(lines))
    print("wrote %s (%d shaders)" % (os.path.relpath(target, ROOT) if os.path.abspath(target).startswith(ROOT) else target,
                                     len(made)))


if __name__ == "__main__":
    main()
