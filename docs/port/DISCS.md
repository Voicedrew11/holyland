# Discs: any release, any of its languages

Holyland plays the North American, European and Japanese discs of King's Field IV. The game code is always ours (the
decomp of the North American program, `SLUS_203.18`); the disc gives only data. A player hears and reads the disc's own
language, and sees its own movies, while the game behaves exactly as our build of the North American release.

| Release | Boots | Serial | Archives | Movies |
| --- | --- | --- | --- | --- |
| North American (*King's Field: The Ancient City*) | `SLUS_203.18` | SLUS-20318 | `DATA\KF4.DAT` (English) | `KF4OP.PSS`, `KF4ED.PSS` |
| European | `SLES_509.20` | SLES-50920 | `DATA\KF4_ENG.DAT`, `_FRA`, `_GER`, `_ITA`, `_SPA` | `KF4OP_E.PSS` ... `_S`, the same for `KF4ED` |
| Japanese | `SLPS_250.57` | SLPS-25057 | `DATA\KF4.DAT` (Japanese) | `KF4OP.PSS`, `KF4ED.PSS` |

## Choosing the archive (`port/platform/disc_release.c`, `port/include/port/disc_release.h`)

A table of releases: what `SYSTEM.CNF` boots, the region, its archives (language, path, movie suffix) and files it
names differently (the European disc's `IOPRP242.IMG` for the program's `IOPRP224.IMG`). `port_disc_open(path,
language)` reads the boot, lists the archives the disc has, and picks the one in the language asked for, else English,
else the first. `port_disc_find` then maps the game's own names: `\DATA\KF4.DAT` to the chosen archive, the two movies
to that language's, a renamed file to the disc's name (the version `;1` kept). A disc not in the table that has
`DATA\KF4.DAT` plays as one archive: Japanese for an SLPS, SLPM or SCPS boot, else English.

The language: `--language en|fr|de|it|es|ja`, else settings.json's `"game": {"language"}`, else the system's
(`LANG`/`LC_*`, Windows' user locale). The player chooses it in F1, General, Language, and on the first-start setup's
Welcome page, on every disc (see "Several discs" below). It takes effect at the next start (the archive is chosen as
the disc opens): the menu offers Restart Now, and the setup restarts as it ends when it was changed.
Each language shows its flag before its name, in the row and in its list, so a player who picked a language they
cannot read still finds the row and their own; English's tells the two Englishes apart (USA: the North American disc,
UK: the European). `language_flag` in `port/ui/disc_choice.cpp`; the pictures are `port/ui/art/flag_*.svg` (Wikimedia
Commons, public domain), made into `port/ui/res/flag_*.rgba` by `tools/ui_masks.py`.

## Several discs (`port/include/port/disc_list.hpp`, `port/ui/disc_choice.hpp`)

A player may add more than one disc and choose between them at each start. The data folder's `launcher.json` keeps
`"discs"` (each a path, its release's serial and its languages) beside `"disc"`, the one to play. A disc is
remembered where it is, never copied, and checked again when it is played; one disc a release (another copy of a
release takes the earlier one's place).

- The Language row offers every language of every release in `disc_release.c`'s table: English twice (the North
  American disc's and the European one's), French, German, Italian and Spanish (European), Japanese. A language is
  dimmed unless its disc is the one played or one in the list that is still there.
- Add Disc..., under it, opens the system's file chooser (SDL's); the disc is checked as the launcher checks one
  (`port/include/port/disc_check.hpp`, shared with the launcher) and joins the list, its languages offered at once.
- Choosing another release's language writes `"disc"` for the next start; Restart Now starts again on it
  (`port_game_restart_on_disc`): through the launcher, which reads `"disc"` after every run of the game and plays it
  when it passes the check, or, started without the launcher, by starting itself again with `KF4_DISC_CHOSEN`, which
  beats `--disc`. A launcher started with `--disc` (RecompLauncher) plays that disc at its next start.
- The launcher adds every disc it is given or shown to the list, so a player's first disc is there already.
- Tests: `KF4_ADD_DISC_FILE=PATH` answers Add Disc... with that file, in the file chooser's place.
- What carries over between discs: the save points' saves, quick saves and the explored automap; save states load only
  on their own disc and language.

`port_disc_info()` gives the boot, serial, region, the languages present and the one played; the log names them:

```
[disc] SLES_509.20 (European release SLES-50920), playing Français from \DATA\KF4_FRA.DAT
```

## What differs, and the data fixes (`port/platform/disc_fixes.c`, `tools/make_disc_fixes.py`)

Every archive has the same members under the same names (about 2,000). Compared with the North American one:

- language: `msg/*`, `menu/*`'s words, `title/*`, `map_view/*`, the fonts (`font.tmr`, `font.txc`, `pause.tx2`) and
  the name fields of `param/item_nam.prm` and `param/magic.prm`; kept as the disc has them;
- single flipped bits from mastering, in maps, monsters and sound banks, different on each disc;
- the Japanese release only: the corrections the North American one made later: Lava Bird and Onyx's tuning in
  `param/chr.prm` (records 158 and 159), and event scripts 32 to 48 bytes longer on maps 026, 036 and 038; and its
  item and spell records' name fields are 16 bytes narrower (the rest of each record moved up), and its spell records
  lack fields the North American program reads;
- the Japanese archive has no `title/logo2.tm2` (the North American boot logo): `ui/title.c` skips it when
  `port_disc_has_member` says it is not there (`patches/game/ui.patch`).

Everything that is not language is made the North American release's at start: `tools/make_disc_fixes.py --us US.iso
--other JP.iso --other PAL.iso` compares each archive's members and writes `port/platform/disc_fixes_data.h`, a few
literal bytes and copies per member (52 fixes, about 3.5 KB of bytes in all), each with the size and FNV-1a hash of the
member it applies to and of what it must make. Named records are first widened to the North American name width (the
names padded with the end code 0xFFFF and kept the disc's), and their names are left out of the output's hash.
`port_disc_fixes_apply` (after `port_disc_open`, before the mods) reads each member, applies the fix only when the hash
matches, checks the result's hash, and serves it through `port_disc_replace_member` as mods' files are. The log:

```
[disc] 43 of the archive's members made the USA release's (docs/port/DISCS.md)
```

(43 on the Japanese disc, 25 on any European archive, none on the North American one.) A new release, or a different
pressing of one, gets no fixes until the tool is run with it: its members' hashes are not in the table.

## The European program's font layout (`game/release_text.c`)

The European font sheets put the half-width letters elsewhere and the message glyphs wider than the North American
program draws them. `ReleaseText_FitMessageFont` (end of `Message_Init`) and `ReleaseText_MenuHalfWidthFirstCell`
(the menus' text drawers) give the European numbers, taken from `SLES_509.20`'s tables; any other disc keeps ours.

## The Japanese program's text boxes (`game/release_text.c`)

The Japanese program counts the menus' text by the full-width cell, with its own limit at each box
(`ReleaseText_Cells(USA, Japanese)` at every call, numbers read from `SLPS_250.57`), centres a line by those cells,
only cuts off a Journal title that is too long, and flows its long texts without keeping words whole. The European
program's limits are the North American ones. A new call of a menu text drawer on the disc's text needs both numbers.
It also starts some texts elsewhere across (`ReleaseText_PenX`: the Magic page's list and description, the Journal's
centred titles; the numbers are SLPS_250.57's pens) and shows weights in kilograms (`ReleaseText_ShownWeightPerKilogram`:
the North American and European programs turn item_nam.prm's kilograms into pounds, × 2.2046; the Japanese program has
no such number). The smith's material labels (`bones_label`...) are still the North American program's: the Japanese
program draws other glyphs there, one a label, from other pens (issue 334, left open).

## Other text

- Mods' `text.json` is written in the English font's codes: it applies only when the disc plays English, and is left
  out (logged) otherwise. `files/` apply on any disc (docs/port/MODS.md).
- The menu and launcher font (`HolylandMincho.ttf`, `tools/make_menu_font.py`) has Latin-1 and Latin Extended-A and
  every character of JIS X 0208 (kana, full-width forms, 6,355 kanji): about 4.5 MB. IPA P Mincho has no `Ÿ`.
- The sharp in-game font (`--font sharp`, Graphics, Font) knows every disc's sheets (`port/gs/shared/font_sheet.cpp`,
  each set by a hash of its cells). The Japanese sheet's kana, kanji and full-width signs are drawn again from IPA P
  Mincho (`port/gs/shared/full_letters.zst`, by `tools/make_full_letters.py`); which character each of its cells holds
  was read by eye and checked against the menus' words and font.txc's messages (`tools/jp_font_cells.py`).
- Save states record the disc's serial and the language played, and load only with the same (the text and fonts are in
  game memory). Quick saves and the save points' saves are the game's own and load with any disc.
- Emulator save import (`port/platform/card_import.c`) knows the North American card folder (`BASLUS-20318S`) only:
  the European and Japanese saves' layout is not checked.

## Holyland's own words (`port/include/port/own_text.h`, `port/text/`)

Everything Holyland adds that a player reads (the F1 menu and the first-start setup, the launcher, notices, the
automap and its creature names, the extended stats, the Item menu's categories and the Smith's costs) is written in
English in the code and shown in the language played: `port/text/fr.inc`, `de.inc`, `it.inc`, `es.inc`, `ja.inc`,
looked up by the English. The launcher, which has no disc yet, uses `game.language` in settings.json, else the
system's language.

- The RmlUi screens translate every text as RmlUi reads it (`ui::SystemTies::TranslateString`): their words need no
  call. Anywhere else the code asks, `port_own_text("...")`, or marks a constant table's English with `OWN_WORD`. A
  sentence with numbers or names is translated as one format (`port_own_text` on the format, `port_own_format`),
  never pieced together, and the launcher's messages put a sentence on its own line and its details (a path, a
  code) on the next.
- The translations use each disc's own terms (its menu words, item and spell names: `tools/text_glossary.py` lists
  them side by side from the three discs), and one translation for an English term throughout. One English word
  with two meanings needs two English words ("Body", the armour slot, and "Chest", the container).
- Words drawn with the game's font (`port_own_glyphs`) need every letter on the disc's sheet; the Japanese sheet has
  only the kana and the kanji the game uses, so a translation it cannot draw shows the English.
- `python3 tools/own_text.py check` (the `own_text_complete` test) finds the English in the code and names any word a
  language lacks, a format whose conversions differ, and text that would be translated in pieces. `missing LANG`
  writes the untranslated as JSON, `merge LANG file.json` takes translations back, `tidy` drops unused ones.
  `port/text/not_words.txt` lists the shown files' text that is not words (CSS classes, ids, names).
- Left English: the developers' tools (save states, the profiler, debug notices), SDL's key names, technical details
  under a message (an error's code, a path), crash reports, and the console's `--progress-lines`.

## Not done

The European program's own changes (50 Hz timing and the like) are not taken: the North American code runs at its
rates. The European disc's `M3PSS.PSS` is not used.
