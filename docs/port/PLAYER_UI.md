# The player menu (RmlUi)

The menu players use: Holyland's settings in King's Field IV's look, drawn with
[RmlUi](https://github.com/mikke89/RmlUi) over the game. **F1** (or a controller's **L3 + R3**) opens and closes it. The
developers' Dear ImGui window (Shift+F1) was removed on 2026-11-24; ImGui still draws the automap and the extended
stats, and the goal is to retire it entirely (the plan is below).

Started 2026-11-18 on `feat/player-ui`. Look and layout drew on Soulbrandt's (the Demon's Souls PC port) for what a
port's menu needs to do: settings as data, a help panel, and moving by keyboard, controller and mouse alike. Its look
is not borrowed.

## What it does now

- Laid out (since 2026-11-20) as a sidebar, the rows and the help: the Holyland logo at the top left over the
  sections (Display, Graphics, Controls, Key Bindings, Gameplay, Map, Hands, Saves, Sound & Menu, Cheats) and the
  version; the section's title and rows in the middle; the focused row's help on the right. Along the bottom, the keys
  for what you can do now: the keyboard's, or the controller's once it was used.
- Every player's setting the overlay had is here: the window size, the PS2's picture fixes, instant mouse look and
  the mouse in menus, the key bindings, the extended stats, the automap and its map help, the hands, the update notice
  (shown only when one is due), the cheats and teleport (Cheats > Teleport: a map of the disc's and a place in it,
  read from the map's file; `port/include/port/teleport.h`). What only the developers' window had and is now gone:
  its own size (settings.json's `overlay.scale` still sizes the automap's and the stats' text), the presenter
  (`--presenter`, settings.json's `display.presenter`), the save-state slots (F5 / F7 keep the quick slot), native
  draw's kinds (`--native-draw`), the debugging tools' buttons (their keys stay: F8, F9 ...), the flash recorder's
  switch (`--flash-recorder`), the rates and the game's readout (Shift+P's profiler, Report an Issue).
- **Notices** while the menu is closed (`#notice`, low in the middle): a save state's or quick save's message from its
  key, read again each picture as the request is taken (`port_player_ui_notice_follow`), the debugging tools' messages
  and a problem report's progress (`port_player_ui_notice`). "Preparing shaders... N%" (`#building`, in the middle)
  while the game waits for the pipelines made before play (`port_gs_shaders_building`).
- **Key bindings**: a row for each action in use, with its four slots (two keys or mouse buttons, two controller
  buttons — a face or shoulder button, a trigger, or an extra one such as a paddle when SDL gives it). Left / Right choose the slot, Enter (or a click on a slot) waits for the next key or button
  (`port_controls_listen`; `port/sdk/controls.c` takes it before the menu sees it), Delete (a controller's Square,
  a right click on a slot) empties it, F1 or five seconds stop the waiting. Every row's help is the same, so the page
  has no help column (2026-12-03): the help is the intro under the title (`SettingTab::intro`, `body.no-help`), with a
  line under it for the focused row's own help (Reset to Defaults) or "Changed from the default.", and the rows take
  the width. The controller's slots are narrower than the key slots (one button's picture each); a key slot fits the widest
  key's picture (Space, 3 U); the action names are a column as wide as the longest (360dp, down to 170dp and "..." if the rows are ever too
  narrow) with the slots right after it, and the rows and the intro end with the slots (at most 700dp).
- **Keyboard**: Up / Down (or W / S) move; Left / Right (A / D) change the value in place; Enter (or Space) opens a
  choice's list, turns a toggle over, or does an action; Esc (Backspace) closes the list, then the menu; Q / E (Page
  Up / Down, Tab / Shift+Tab) change the section; Delete empties a binding's slot; F1 closes. F11 still switches full screen.
- **Controller**: d-pad or left stick (held: repeats), Cross (A) chooses, Circle (B) backs out, Square (X) empties a
  binding's slot, L1 / R1 change the section, Start or L3 + R3 close it.
- **Controller pictures** (2026-11-21): once a controller was used, the prompts along the bottom, the section keys
  in the sidebar and the controller slot of each key binding show its buttons as pictures, in its own family's look:
  PlayStation's (Cross, Circle, L1), Xbox's (A, B, LB; also Steam Deck and other controllers) or a Switch's (B, A, L,
  where SDL's south, east and left shoulder sit). The family comes from SDL's type of the controller that was pressed
  (`SDL_GetGamepadTypeForID`), and of the first one open when the menu opens. Pictures from Kenney's Input Prompts
  fonts (CC0), outlined; `port/ui/pad_glyphs.hpp` holds each family's table. Keyboard keys keep their boxes.
- **Mouse**: over a row focuses it; a click is Enter; the arrows either side of a value step it; a click on a list's
  choice picks it; a click on a tab shows it; the right button is Back; the wheel scrolls.
- **The hint** (2026-11-21): at each start, until the player opens the menu, a small plate in the top right corner shows its
  keys and "Settings", on a soft dark box: F1 for the keyboard, or L3 + R3 as the controller's own pictures. It
  follows the input in use while it shows (a key: F1; a controller's button: that controller's). It shows for 8 s
  from the start of play (two seconds of the game's own clock: the pictures start earlier, while the renderer's
  pipelines are made), with the controller's keys if one is connected, and for 5 s whenever a controller is
  connected later. Opening the menu hides it for the rest of the run; the next start shows it again.
  Not under a pad script (`--input`), so test runs' pictures are as they were. It is the menu's document with
  `body.closed`: only `#hint` shows, written by `hint_rml()` in `player_ui.cpp`.
- **Sounds**: the game's own menu sounds, the first four of its se_com bank, as King's Field IV's menus play them
  (`Sound_PlayMenu`) and at its sound volume option: the cursor's for a move, a list's highlight, a tab or a value
  that changed; Cross's for opening the menu or a list, a choice, a toggle, an action, a slot listened for (and the
  key that filled it); Circle's for closing the menu or a list and emptying a slot; the refusal for Confirm on a
  row with nothing to do and a click on a dimmed row. Nothing when nothing changed (Up at the top). The model gives
  each input its cue (`MenuCue`, tested in `ui_menu_test`); `game/menu_sounds.c` plays it and sends it to the
  sound driver at once, so it is heard while the menu holds the game paused. Nothing plays before the game has
  loaded its sounds or while it loads them again (`Sound_Loaded`, patched into `sound/sound_game.c`). The test
  pictures' presses make no sound.
- A row whose value came from the command line says so ("command line"), and its help explains it.
- While it is open the game sees no input, and is paused if "Pause while open" is on (the same setting the overlay
  used).
- It is the top layer: drawn over the ImGui layers (the full map, the extended stats beside the game's menus), and it
  has the input over them. Opened over the full map, the map waits under it and has the keys (M, Esc) back when it
  closes. Who has the input, and so whether the game is blocked and the mouse let go, is decided in one place,
  `port_overlay_holds_input` (port/overlay/overlay.cpp), which port/sdk/controls.c asks at each vblank; the layers
  only open and close.
- Changes apply as the overlay's did (`port_live_set`, `port_settings`, `port_options`) and settings.json is written
  as before. The menu itself saves nothing of its own. A settings.json that is not valid JSON is moved to
  `settings.json.bad` at the start and the defaults are written in its place, so the changes are saved again; one
  that cannot be read (another program holds it) is left alone, and nothing is saved that run (port/overlay/settings.c).
- **Game speed** (Gameplay) is live: its row goes through `port_live_set(PORT_LIVE_GAME_SPEED, ...)` and
  `port/platform/kernel.c` re-anchors the vblank pacing when the clock a vblank takes changes, so 1x to 2x in
  quarters is chosen and heard in play, either way; `KF4_SET_AT=VBLANK:game_speed=N` drives the same path in
  test runs. The clock runs the speed only while the play simulates: `game/frame_interp.c`, at its hook in the
  patched `GameLoop_DrawFrame`, marks the clock (`port_clock_played` / `port_clock_stopped`,
  `port/platform/video.c`) from `Quick_WhyNotInPlay` (`game/quicksave.c`), so the game's pause, an open
  message, a menu, a map or screen fade and a movie's loop keep the PS2's 1x whatever the row says.

## The first-start setup

Started 2026-11-22 on `feat/setup`, on the shape of Verdite2/3's and KFII-PC's onboarding (`KFII-PC/docs/SETTINGS.md`,
"Onboarding"): presets as starting points, then a page per subject the player walks to the end. Here it is in the
game, in the menu's own window, not in the launcher.

- **When**: at the start of play (the hint's moment, two seconds of the game's clock, in place of the hint) while
  settings.json's `"overlay": {"setup_version": N}` is below `SETUP_VERSION` (`port/ui/setup_model.hpp`, 1 now). A
  missing key is 0, so a player with settings from before sees it once too. Raise `SETUP_VERSION` to show it to
  everyone again. `KF4_SETUP=1` shows it regardless. Never under a pad script (`--input`) or with
  `KF4_OVERLAY_SHOT` (test runs' pictures stay as they were). The game is held still while it shows, whatever
  "Pause While Open" says (`port_player_ui_setup_open`, `port_overlay_paused`).
- **Again**: Display, Run Setup Again. Its Welcome then has Cancel, which puts back every setting the setup can
  touch as it was when it opened (Esc on the Welcome does the same).
- **The pages** (`port/ui/setup_pages.cpp`, a table): Welcome (the cards), Controls, Display, Gameplay, Quick Slots,
  Emulator Saves, Finish. Left out on purpose (2026-11-22, the owner): the sky, the draw distance, game speed, and the map
  and menus (automap, minimap, extended stats, item categories, notices); F1 has them. Their rows are the menu's own (`SettingRow`s found by section id and label,
  `find_setting_row`), so a row behaves and is saved exactly as in the menu, and each change shows at once on the
  game behind. The setup's own rows (the cards, Skip, Cancel, Input Device, Next, Finish) are `SetupOwn`.
- **The cards** each set their preset's values (the `presets` table: Original, Balanced, Modern) and the
  settings every player gets, then go to the next page. **Current Settings** (offered when there was a settings.json)
  goes on with nothing changed but the depth. **Skip** (first start only) gives only what everyone gets.
  Text in the setup and the menu follows the UI copy rules: standard settings terms, Title Case labels, help of at most
  two short sentences that leads with what the option does.
  The card whose values the settings match is lit, so a run again shows where the player is.
- **Emulator Saves** (`port/ui/emulator_saves.hpp`, the reading in `port/include/port/card_import.h`, first written by
  Solaire in PR #238): the King's Field IV saves on the memory cards PCSX2 and RetroArch keep (their memcards and
  saves folders; images and PCSX2 folder cards), a row each; a row imports its save into a free slot, its own
  number's when free. A Holyland save is never replaced; a save already held shows "Already in slot N". My Save Is
  in a Different Location opens the system's file chooser (SDL's) for a card elsewhere. `kf4 --import-card FILE`
  does the same from the command line.
- **Given to everyone, never asked** (the `granted` table): full screen, vsync on, Bicubic, Keep, internal
  resolution Auto (from the screen's height), anisotropic 16x, texture LOD Auto, the PS2 video fixes at their
  defaults, and Depth High (Current Settings keeps the player's).
- **Controls**: Input Device (keyboard and mouse, or a controller: chosen from whether one is connected) only
  chooses which rows the page shows; both always work.
- **Previews** (`port/ui/setup_view.cpp`), over the focused row's help: what the sticks and keys do (Controls); a
  screen of the monitor's shape with the 4:3 or wide picture and the gauges (Display); the hands' three cards at their
  corner, size, layout and shape (Quick Slots), in the game's proportions (game/hands_cross.c's, on a 4:3 HUD also in
  widescreen); each page's choices (Finish).
  Boxes the style sheet draws (`body.setup` in `kf4.rcss`), from the settings as they are now.
- **Checked at each start**: `setup_problems` logs `[ui] setup: ...` for a named row that is not in the menu, or a
  preset or given value its row cannot hold. Nothing logged: all well.

The presets, for the owner to look over:

| row | Original | Balanced | Modern |
|---|---|---|---|
| frame rate | 30 | the monitor's | the monitor's |
| widescreen | off | off | Fill Screen |
| anti-aliasing | FXAA | SMAA | SMAA T2x |
| font | Original | IPA Mincho | IPA Mincho |
| twin-stick | off | on | on |
| stick turn speed | 1x | 1x | 1x |
| attack tracking | Auto | Auto | Auto |
| door speed / auto-loot gold | 1x / off | 1x / off | 1x / on |
| quick slots | off | off | on |
| instant smith | off | off | off |

The sky (PS2), draw distance (1x) and game speed (1x) are not set by the presets: they keep settings.json's, whose
defaults are those.

A new page is an entry in `pages` (its rows by section id and label, and a `PreviewKind`); a new preset value is an
entry in `presets`; neither needs code. `ctest -R ui_setup` checks the flow on stand-in rows; the start's check
checks the tables against the real rows.

**Draw distance in a player build**: with `KF4_PLAYER_BUILD` (the `*-release` presets and the launcher's build,
`launcher/build_local.cpp`) the draw distance is held at 1x (`port_draw_distance_locked`,
`port/include/port/platform.h`; `--draw-distance` still chooses). Depth's two levels, High and Low, are open in every
build.

## Files

| file | what |
| --- | --- |
| `port/include/port/player_ui.h` | the C entry points: init, events, open / visible, draw, test pictures |
| `port/ui/player_ui.cpp` | RmlUi set up; the page written as RML from the rows and the model; input |
| `port/ui/menu_model.hpp/.cpp` | moving about: focus, lists, tabs, binding slots, the pointer, each input's sound cue (no RmlUi, no settings): `tests/ui_menu_test.cpp` |
| `port/include/port/menu_sounds.h`, `game/menu_sounds.c` | the game's menu sounds, played for the menu |
| `port/ui/pad_glyphs.hpp/.cpp` | a controller's buttons as pictures: the family of an SDL controller type, each family's code points in Kenney's fonts, a binding's button: `tests/ui_pad_glyphs_test.cpp` (checks the face buttons against SDL's own labels) |
| `port/ui/settings_rows.hpp/.cpp` | **the settings, as data**: tabs and rows; `find_setting_row` |
| `port/ui/setting_row.cpp` | one row's shape, value text, stepping (the menu's and the setup's alike) |
| `port/ui/rows_rml.hpp/.cpp` | a page's rows and the focused row's help as RML (the menu's and the setup's) |
| `port/ui/setup_pages.hpp/.cpp` | **the first-start setup, as data**: pages, presets, what everyone gets |
| `port/ui/setup_model.hpp/.cpp` | the setup's moving about (pages, cards, Skip, Cancel): `tests/ui_setup_test.cpp` |
| `port/ui/setup_view.hpp/.cpp` | the setup's page as RML: the steps, the heading, the previews |
| `port/ui/emulator_saves.hpp/.cpp` | the Emulator Saves page's list: PCSX2's and RetroArch's cards found or chosen, imported |
| `port/ui/ui_render.hpp/.cpp` | `ui::Recorder`, RmlUi's `RenderInterface`: geometry and textures recorded into a `ui::Frame` |
| `port/ui/ui_frame.hpp` | `ui::Frame`: one picture's triangles, draws, texture uploads and releases (no Vulkan) |
| `port/platform/present_vk_ui.hpp/.cpp` | the Vulkan presenter's drawing of a `ui::Frame`: pipeline, textures, buffers |
| `port/ui/shaders/ui.vert`, `ui.frag`, `ui_spirv.h` | its shaders; `tools/ui_shaders.sh` writes `ui_spirv.h` (committed) |
| `port/ui/res/menu.rml`, `kf4.rcss` | the document and its look |
| `port/ui/profiler_overlay.hpp/.cpp`, `res/profiler.rml`, `res/profiler.rcss` | the profiler (Shift+P): a second document in the menu's context, under the menu, shown while the game keeps its input (docs/port/PROFILING.md) |
| `port/ui/profiler_charts.hpp/.cpp` | its charts: elements that draw their own rectangles (`<profile-bars>`, `<profile-columns>`, `<profile-timeline>`) |
| `port/ui/frame_snapshot.hpp/.cpp`, `run_snapshot.hpp/.cpp` | what it shows, copied out of the frame profiler's record and the profile run: `tests/ui_frame_snapshot_test.cpp` |
| `port/ui/art/*.png`, `tools/ui_ornaments.py`, `tools/ui_masks.py`, `port/ui/res/*.alpha` | the logo and the ornaments (the window's corners, the soft box the sidebar's shade fades with): `ui_ornaments.py` draws the ornaments, `ui_masks.py` makes the alpha masks the game carries from its table (all committed; run them after changing a picture) |
| `port/ui/game_menu_art.hpp/.cpp` | the game's own menu art: `menu/menu.tmx`'s textures read from the disc and decoded for RmlUi (`game-menu/<tbp>-<look>.tex`): `tests/ui_game_art_test.cpp` |
| `port/ui/res/fonts/` | `HolylandMincho.ttf`, every word: IPA P Mincho (the proportional cut of the Mincho the game's own letters are drawn again from, `tools/make_font_letters.py`) cut down to its Latin letters, without embedded bitmaps (so every size is anti-aliased), and renamed as the IPA Font License asks of a changed font (`tools/make_menu_font.py`, `IPA_Font_License_Agreement_v1.0.txt`); one weight, no italic; `kenney_input_{xbox_series,playstation_series,nintendo_switch}.ttf` (controller pictures, Kenney's Input Prompts 1.5, CC0: `CC0-Kenney-Input-Prompts.txt`; their glyphs are in the private use area from U+E000, so each is its own family) |
| `cmake/rmlui.cmake`, `cmake/ui_assets.cmake` | RmlUi and FreeType built from `third_party/`; `res/` carried in the game as arrays |
| `third_party/rmlui`, `third_party/freetype` | copied in (see their `UPSTREAM.md`), so a release builds offline |

It is built with the Vulkan presenter only (`KF4_HAVE_PLAYER_UI`). With `--presenter sdl` or `--renderer gs` there
is no player menu and F1 opens the overlay as before.

## Adding a setting

Add a `SettingRow` to its tab's array in `port/ui/settings_rows.cpp`: label, help, kind (`choice`, `toggle`,
`number`, `action`, `heading`, `binding`), its choices or range, and `get` / `set` (or `act`). Optional: `describe`
(text for the value: "Auto (2x)"), `shown` (hide the row), `enabled` (dim it), `overridden` (the command line chose
this run's value), `note` (a changing line under the help: the cheats' last message). A `binding` row names its
`action` (a `PortAction`) and is shown while `port_controls_action_used`; the Key Bindings rows are made from
`ACTION_COUNT`, with a heading before each group in `binding_groups`. A new section is a new entry in `tabs`; its `intro` (words under the title) replaces the help column for a
section whose rows all share one help; its own `shown`
hides it (Cheats is hidden until the player clicks the Holyland logo five times in a row, each within 1.5 s, which
sets `cheats_shown` in settings.json; five more hide it again). Nothing
else changes: the model and the page take any row.

A row's label and help are English and shown in the language played (docs/port/DISCS.md, "Holyland's own words"):
add their translations to `port/text/*.inc` (`python3 tools/own_text.py missing fr`, then `merge`), using the disc's
terms. A `describe` that builds text from numbers uses one format through `port_own_text`.

## The look

`kf4.rcss` has the palette at its top: cold iron and ice, taken from the game's own window frame (2026-11-21; before
it dark iron and amber, and before that blue-grey and IM FELL English). The game's black panel and wisps of ice for the
window (the iron frame and corners only when the disc lacks them), every word in the game's Mincho, titles in ice blue, a soft glow fading in
from the left for the focused line (no bars or diamond rules, 2026-11-21), text in cool white; one accent throughout, ember only for warnings and
a key being listened for. RmlUi has no default style sheet:
every element is inline until the sheet says otherwise (hence `div, h2, p { display: block }`).

The recorder draws triangles, textures and scissor clipping only. So the sheet uses borders, colours and the
straight gradients (`horizontal-gradient`, `vertical-gradient`, made of vertex colours). It does not use
`linear-gradient` and the other shader gradients, `box-shadow`, `filter`, `transform` or `mask-image`: RmlUi then
leaves them out, and the recorder logs the first of each kind. The only images are the menu's own alpha masks
(`res/*.alpha`: "KF4A", width, height, a byte of alpha a pixel), white and coloured by `image-color`, so the game needs
no image decoder; the logo, the corners and the soft box are. Textures RmlUi makes between pictures (loading the document) go with the next
picture.

## Testing

- `ctest -R ui_menu`: the model. `ctest -R ui_setup`: the setup.
- Pictures without anyone at the screen: `KF4_OVERLAY_SHOT=ui-<tab>[:keys]@vblank,...` opens the menu on a tab,
  presses the keys once (`up down left right confirm back next previous clear`, separated by `.`; `xbox`,
  `playstation`, `nintendo` or `keyboard` show the prompts as if that was used last; `ui-setup-<page>[:keys]` shows the
  setup on that page (`welcome controls picture play hands ready`); the sections are `display graphics controls keys gameplay interface general mods cheats`, `cheats` only with `"overlay": {"cheats_shown": true}` in the data folder's settings.json), and writes
  `overlay_ui-<tab>[:keys].png` into `--dump-dir`. `shown@vblank` pictures the window as it is, opening and closing
  nothing (a page the game opened itself, such as a mods site link's). Use a scratch `KF4_DATA_DIR`, since the keys change settings and
  the run writes them:

  ```sh
  KF4_DATA_DIR=/tmp/ui-data KF4_OVERLAY_SHOT="ui-display:down.down.down.confirm@1300,ui-graphics@1330,closed@1360" \
    out/linux-clang/kf4 --disc <image> --input tests/newgame.pad --teleport 900:009 --invincible --no-audio \
    --saves none --frames 1400 --dump-dir /tmp/ui-shots
  ```
- Checked on 2026-11-18: ASan + UBSan run (`out/linux-clang-asan`), with no reports from the menu, RmlUi or
  FreeType; Vulkan validation layer, with no errors from the menu's drawing.

## Retiring ImGui: the plan

Still in ImGui (`port/overlay/`), to move over one at a time:

1. ~~**Key bindings**~~, 2. ~~**the mods' own settings**~~, 3. ~~**window size and the PS2 picture fixes**~~: moved
   on 2026-11-20 (the Key Bindings, Gameplay, Map, Hands, Display and Graphics sections).
4. ~~**Notices**~~: moved on 2026-11-24 (the save-state, quick-save and debug toasts, "Preparing shaders"); the
   update notice already was the menu's (General) and the title's pop-up.
5. **In-play views**: the automap's full map and minimap, the stats panel over the game's menu. These need images
   (`LoadTexture` / textures the game makes) in the recorder.
6. ~~**Developer tools**~~: the profiler (Shift+P) moved on 2026-11-24, an RmlUi overlay of its own in the menu's
   context (`port/ui/profiler_overlay.hpp`, `res/profiler.rml`, docs/port/PROFILING.md); teleport moved to Cheats the
   same day and the rest of the developers' window (Shift+F1) was removed. Once item 5 is moved, `third_party/imgui`
   and the ImGui backends go.
7. **The SDL presenter** (`--presenter sdl`): draw `ui::Frame` with `SDL_RenderGeometryRaw` (the launcher does
   this already: `launcher/window.cpp`, `Window::State::draw`) (premultiplied blend
   mode), so the menu exists there too.

The game's own art from the disc (2026-11-21, a trial on `feat/ui-game-art`): when the disc has `menu/menu.tmx`, the
window is dressed in King's Field IV's own menu window (`body.game-art` in `kf4.rcss`): its soft black panel and the four
wisps of ice added along its sides, the pieces and places of the game's Settings screen (`menu/option_para.dat`, parts 0
and 31 to 34). Each part of a `menu/*_para.dat` is a 0x60-byte `TexturedRectDef` (two corners in 12.4 with 0x6C00 and
0x7900 off, ST, colour, TEX0) whose TBP0 and CBP name one of `menu.tmx`'s textures; `Menu_SetBlendMode` 0 blends
over, 1 adds. Not yet: the game's font, the title and line glows (their words are drawn into the textures).
