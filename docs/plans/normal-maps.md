# Generated normal maps (prototype)

Branch `feat/normal-maps`. Experimental; not ready to merge.

## What it does
Bumps on the world (map records) only, in the scene renderer. F1 Graphics: **Normal Maps** (Off to 400%) and **Light From
Shading**, both live. `KF4_SCN_NORMALS=<strength, 1 = 100%>` and `KF4_SCN_NORMALS_SHADING=1` override the settings;
`KF4_SCN_NORMALS_SHOW=1` colours surfaces by where their light comes from (green the game's lights, red the stand-in,
blue the shading).

- Maps: `port/gs/scene/normal_map.{h,cpp}` (test `tests/normal_map_test.cpp`), made from each sampled texture's
  brightness as it is made, following the broader shapes.
- Shaders: `port/gs/pc/shaders/scn_bump.h` (`SCN_BUMP` variants, `tools/build_shaders.py`). The light's direction is per
  triangle, in the vertex stage; the pixel's colour is scaled by its normal's light over a flat one's, before fog.
- The normal maps sit in the draws' texture table; the record's `dest_offset` carries the table index and strength.

## Choices made with the owner
World only, generated in game from brightness, game lights with a stand-in where they give little, prototype first.
Owner's feedback: the first generator was invisible at 100% and looked like a field of pits at 300%; hence the
shape-following generator and the shading switch. No verdict yet on those two.

## Open
- GPU cost and added texture memory not measured. Normal textures are made even when Off (so the slider is instant).
- Near-camera triangles that arrive as GIF primitives get no bumps (seen in headless pictures; popping not checked).
- Light direction per triangle: neighbouring triangles can be lit from different sides.
- The checked spots are lit mostly by baked colour, little by directional lights.
- Only placed program 0x000 (`KF4_SCN_ND_PLACED` on, indirect records); nothing without them.
- Not checked: motion and shimmer, mirrored textures, pictures between, MoltenVK, Windows, the menu rows on screen.
- The menu rows' translations have not been checked by a speaker.
- Idea not taken up: a faint light carried by the player, which would make the relief shift as you walk.

## Testing
Scripted headless runs need `--native-draw on`, and draw only the dumped vblank. With Off, pictures were byte-identical
to main at maps 63, 9 and 13 (before the generator rework and the shading switch; rechecked at 63 after the slider).
