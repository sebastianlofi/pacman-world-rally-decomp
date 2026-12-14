# Definitive content: every version's exclusives in the PC build

The enhanced PC build is the "definitive" edition. It contains the content
that only shipped in other versions of Pac-Man World Rally, above all the PSP version's extra
track, modes, characters and arenas, and the intro movie (taken from the PSP image).

This file describes how it works. It holds **no game data** (no assets, no game text, no extracted bytes):
everything below is facts about where the data is in a copy the player owns, and how the enhanced
build gets it from there.

All of it is built: Part A in hook sets 12, 18 and 11, the importer and converters (Part B)
run at import, and Part C's packs are loaded through `content-path` (hook set 01). The menus
show the PSP entries only for content that is installed.

## Contents

- [What is exclusive, and what the PC already has](#what-is-exclusive-and-what-the-pc-already-has)
- [Principles](#principles)
- [Part A: switch on what the PC already has](#part-a-switch-on-what-the-pc-already-has)
- [Part B: the importer (PSP data from the player's own copy)](#part-b-the-importer)
- [Part C: content that needs imported data](#part-c-content-that-needs-imported-data)
- [Unlocks and installed content](#unlocks-and-installed-content)
- [Save data](#save-data)
- [What cannot work](#what-cannot-work)
- [Hooks](#hooks)
- [Rules](#rules)

## What is exclusive, and what the PC already has

| Item | Shipped on | Data needed from another version | PC code / data already present |
| --- | --- | --- | --- |
| Mappy and Mr. Driller (karts 16 and 14) | PSP | **none** | Complete kart models and menu art in the PC packs; the code forces both locked (`SetCodeVariable` case `0x82E`) |
| Two more battle arenas (battle worlds 3 and 4; likely Arctic Iceberg `FTa` and Spooky's Castle `SCa`) | PSP menus | **none** | Both arena packs ship on PC; the menu entries are the PSP branch of the interface |
| Letter Hunt mode | PSP menus | **none** | Letters and level scripts in every PC `*_l1.xpc`; save slots, code variables, results screen; only the menu entry is PSP-only |
| "Challenges" menu (Letter Hunt, Clockbuster, Time Trial) | PSP | none | Menu art and elements in `Intrface.xpc` (PSP branch) |
| Subterranean Speedway (track 16, `SS`) | PSP | **`SS_L1.xpp`, `SS_L2.xpp`** + PSP race progression | Track name, level-select picture, music (`Subterra.ogg`), slot 15 of every save array |
| Clockbuster mode (stopwatch versions of the courses) | PSP | **16 `*_L2.xpp` packs** | Menu art, results screen, save slots, code variables, and a progression that already lists `*_L2` packs |
| Classic Cup with 4 races, Rally Cup with 16 | PSP | PSP race progression (`mcp.xpp`) | the cup logic |
| PSP unlock rules (Mappy / Mr. Driller, letter hunt and clockbuster level chains; the PSP's Nightmare rule via letter hunt + clockbuster golds is **not** used: Nightmare keeps the PC rule) | PSP | none (code port) | the PSP Nightmare rule is compiled into PC already, gated on "platform = PSP" |
| Intro movie | PSP (also on the PS2 and GameCube discs, which are not supported sources) | **one movie file** (`Intro.pmf`) | `State_Movie` exists; the PC `FMVideo` plays nothing |
| French, Spanish, Italian, German text | PSP (EU) | **5 text tables** | English only in the PC interface pack (optional item) |
| Ad hoc wireless multiplayer | PSP | – | **cannot work** ([below](#what-cannot-work)) |

Not exclusive to any version: karts (the kart packs are identical apart from button art),
weapons, cheats, cups and battle types. The Xbox prototype adds nothing playable (two early tracks
and one arena that retail also has); cut items such as Mirror cups exist only as names.

## Principles

1. **The default build does not change.** Everything is behind `PMR_ENHANCED`; hooks follow the
   [hook-point rules](../README.md#hook-point-rules).
2. **Content is a setting.** `enhancements.ini` `[Content] Mode = Original | Definitive` (and the
   in-game Options page, 2.9). `Original` behaves exactly like the retail PC game, so the two can
   be compared. Default for the enhanced build: `Definitive` when the imported data is present,
   else the parts of Definitive that need no import (Part A).
3. **The player's own copies only.** Nothing from any version is in this repository or in a
   release. The importer reads the player's PC install and, optionally, their PSP image
   (GameCube and PS2 copies are not supported), and writes converted files to the enhanced
   build's user-data folder
   (`IPlatform::UserDataPath()`, `content/`). The PC install is never modified.
4. **Original files are preferred.** Where a PC-quality version of the same asset exists in the
   player's PC packs (same texture name), it replaces the PSP one.
5. **No invented content.** Rules, unlock conditions, scripts and layouts come from the
   versions that shipped them. Where two versions disagree (unlock rules), the definitive rule is
   the union of both, never a new condition.

## Part A: switch on what the PC already has

No import is needed for Mappy, Mr. Driller, the two arenas, Letter Hunt, the Challenges menu and
the PSP unlock rules.

### A1. The platform branch of the interface

All versions share one interface source. Each interface pack holds both platform branches, chosen
by an interface variable bound to **code variable `0x258`** (interface name
`Platform_(0-PC_1-PS2_2-GCN_3-XBOX_4-PSP)`). On PC, **PSP `GameSettings_Process::GetCodeVariable`**
(0x00446240, `src/PMR/big12/Settings.cpp`) returns 0 for it (`case 0x258: break;`). The PSP-only
elements in the PC's `Intrface.xpc` include the Challenges entry, Letter Hunt, Clockbuster, battle
worlds 3 and 4, the four-world Classic layout, the 16th level-select slot, and also network play
and PSP-specific screens (PSP controller picture, PSP legal text, PSP cursor layout).

Design: **per-element platform override** (`ENH-HOOK: platform-branch`, `hooks/18-platform-branch.patch`,
`game/PlatformBranch.h`). Every page that branches has its own page variable
`Platform_(0-PC_1-PS2_2-GCN_3-XBOX_4-PSP)` bound to code variable `0x258`; element conditions
(**PSP `InterfaceManager_Process::CheckConditions`** 0x00455CE0) and rule tests
(`ValueCheck` 0x00456230) compare it with 4 or 0. While an element of an installed PSP feature is
evaluated (the PSP element and its PC twin, so exactly one shows), and for the rules of the cup
pages whose navigation follows the PSP layout, the variable reads 4; everything else reads 0. The
character select reaches Mr. Driller / Mappy through `unselectedFace_14/16` + `link_14/16` (the
1P select and the grid layout: A2). The original allow-list, by element
name:

| Allow (read PSP branch) | Keep PC branch |
| --- | --- |
| `challenges_(PSP)_*`, `i_4_challenges_(PSP)`, `i_3_Letter_Hunt_(PSP)`, `i_4_Clockbuster_(PSP)` (only when the L2 packs are imported) | `i_3_active_NETWORK_PLAY_(PSP)` (network play stays hidden) |
| `world_N_PSP`, `PMWR_world_N_PSP`, `Level_Image_PSP`, `i16_world_15_(PSP)` (only when SS is imported) | legal text, controller pictures, `1P..4P_Cursor_*`, `PlayerNumber_*` |
| `i_4/5_invisible_Battle_World_3/4_(PSP)` | prompt fonts (PC / controller glyphs, `input/`) |
| `Classic_Images_PSP`, `i_50..53_classic_world_*_PSP` (only when SS is imported) | everything else |

The table is data in `game/PlatformBranch.cpp` (by element; the rules by page); the element being
evaluated is `CheckConditions`' own argument.
**Code that reads `0x258` outside the interface** (the Nightmare unlock rule in
**PSP `State_Game::Heartbeat`**, 0x00419A40) keeps reading 0, so it applies the PC rule (Rally
Cup gold on Hard) with any content installed (Nightmare always uses the PC rule).
The hook only changes the page variable while the interface evaluates, so that code is not reached.

### A2. Mappy and Mr. Driller

- `ENH-HOOK: character-lock` in **PSP `GameSettings_Process_Game::SetCodeVariable_Internal`**
  (0x004108C0, `src/PMR/agents/m1_004108C0.cpp`, case `0x82E`): in `Definitive` mode skip the
  `if (p1 == 16 || p1 == 14) value = 1;` clamp (the PSP build has none). **Patch:**
  `hooks/12-psp-characters.patch` (with `psp-unlocks` below; `[Content] Mode` in
  `enhancements.ini`, default `Definitive`, read through `hooks::DefinitiveContent()`).
- Unlock rule (union of PC and PSP): gold in all five cups on Normal unlocks Pooka (PC) **and**
  Mappy (PSP); on Hard, Fygar (PC) **and** Mr. Driller (PSP); Easy unlocks the Prince (both).
  Added after the PC block in **PSP `State_Game::Heartbeat`** (0x00419A40,
  `src/PMR/agents/w1_00419A40.cpp`; PSP 0x00018B1C–0x00018DC4) as `ENH-HOOK: psp-unlocks`.
  Starting locks stay the PC ones (the PSP starts with Pooka and Fygar open; `Original`-style
  progression is kept for them).
- Character select (rounds 8 / 9, `game/CharacterSelect.h`, `game/CharacterWheel.h`, through the
  `interface-overlay` hook of `hooks/10-options-overlay.patch`): the PC's 1P select is a different
  page from the 2-4 player one, the 3D wheel (**PSP
  `GameSettings_Process_Game::GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED`**, 0x0040E700: 15
  slots, none for karts 14 and 16); only the 2-4 player face grid has `unselectedFace_14/16` +
  `link_14/16`. The PSP's interface pack has no wheel. In `Definitive` mode the 1P select stays the
  PC wheel with 17 slots: a copy of the wheel page with two more places (P / Q between H and I at
  the back, every place re-spaced along the PC ring), slot 16 = Mr. Driller (kart 14) and 17 = Mappy
  (kart 16) after Ms. Pac-Man. Their portraits come from the face grid, their name logos, stat bars
  and weight classes from the grid's details window; two more confirm rules set karts 14 / 16, and
  the lock query answers for slots 16 / 17 (`ENH-HOOK: wheel-slots`, `hooks/12-psp-characters.patch`).
  An interface page has at most 42 variables, so the two new slot variables reuse `unused` (32) and
  `b_activeCharacterLocked` (39, the same query as `b_available:A`, whose readers read that one now).
  Locked, they show the wheel's own lock art and cannot be picked, like the PC's locked characters.
  The centre shows their 3D kart and driver: the PC data has wheel models for the 14 PC characters
  only, so four model elements (copies of Ms. Pac-Man's, same place, size and camera) play their race
  motions from their own Kart.xpc entries (14 / 16; the race's kart + driver model set, the same kind
  of set the PC wheel's motions use): idle and driving idle, and when picked Mr. Driller's item
  pickup cheer / Mappy's race-won loop. They sit in the kart where the PC characters stand beside it.
  The two entries are loaded when the wheel page is created and released when it is released
  (`ENH-HOOK: wheel-models`: the file streaming's kart pack access and the slot release). The 2-4 player face grid and its cursor pages are shown in the PSP grid layout the PC data
  carries as each element's event 4 (eight per row, x 77..560; the PC places put Mr. Driller on Fygar
  and Mappy on Erwin), and the PC player tags `1P..4P_Cursor_nonPSP` get the places of their PSP
  twins; locked characters show as locked faces (`bLocked_k14/16`, code 0x82E), as on the PSP.
  `Original` mode: the PC wheel and grid.
- CPU opponents: once unlocked, both are in the CPU roster like everyone else (
  `hooks/11-cpu-roster.patch`, `game/CpuRoster.h`); locked characters never race as CPU (the
  original's own rule, kept).

### A3. Two arenas

Reading the PSP branch for battle worlds 3 and 4 (A1) shows them; the packs and the 6-entry
battle unlock array are already there.

### A4. Letter Hunt and the Challenges menu

Menu entries via A1; the mode itself (game mode 9, `letterHunt` level objective, results screen,
saves) already runs on PC data. The PSP letter-hunt level unlock chain (code variable
`0x820` block in **PSP `State_Game::Heartbeat`**, PSP 0x00018A0C–0x00018B10) is in
the definitive unlock rules (`game/Unlocks.h`). Clockbuster stays hidden in the Challenges menu until its packs are imported.

## Part B: the importer

A separate tool the player runs once (like the glyph importer, `input/GLYPHS.md`), also callable
from the enhanced build's first-run screen. It is the only component that touches other versions'
files.

- **Inputs:** the PC install (required: it is the source of PC-quality textures), and optionally
  the PSP UMD image (`.iso`, `.cso`). GameCube and PS2 images are recognised and refused ("GameCube
  and PS2 copies aren't supported; add your PC copy, and optionally a PSP copy for the extras").
  Container readers: ISO 9660, CSO (zlib blocks); the GameCube FST / CISO and PS2 readers stay in
  `content/` for the `pmr_content` tools and that detection. Only the files below are read.
- **Identification:** by file list and sizes per known release (PSP EU v1.03 `ULES00705`; other
  PSP releases are expected to work but are verified one by one), never by downloading anything.
- **Output:** `UserDataPath()/content/` with converted packs in PC format, the movie, a manifest
  (source file hashes, importer version, per-item status). Re-running is idempotent; a newer
  importer re-converts. The PC data goes to `UserDataPath()/game/` as is, the
  PSP files the importer reads are kept as originals in `content/source/psp/` (so a
  newer importer converts them without the disc), `content/manifest.ini`; pipeline, formats and
  layout in [setup/README.md](../setup/README.md).
- **Files read from the PSP image:** `PSP_GAME/USRDIR/SS_L1.xpp`, `SS_L2.xpp`, the 15 other
  `*_L2.xpp`, `mcp.xpp`, `Kart.xpp` (only its three button textures are used, for the generated
  glyphs, input/GLYPHS.md), optionally `movies/PSP/Intro.pmf` and `LOC/PMR.*` (about 125 MB in all).
  `movies/PSP/Intro2.pmf` is byte-identical to `Intro.pmf` (same SHA-256), so it is not read.

### B1. PSP pack → PC pack conversion

PSP packs (`.xpp`) and PC packs (`.xpc`) share the container: little-endian, the same block
layout, 32-bit offsets (the PSP entry header has two more words, a localised-string table). What
differs is the payload of some resource kinds; measured on the 15 courses both versions have
(details: [FORMATS.md](FORMATS.md), "Inside the data section"):

| Resource | PSP | PC | Conversion |
| --- | --- | --- | --- |
| Textures | 4 / 8-bit CLUT, PSP GE swizzle (formats 0x44 / 0x48 / 0xc4 / 0xc8) | RGBA8 (0xa0), DXT1 (0x41), DXT5 (0xc5) | **Implemented** (`ConvertPackTexturesToPc`): by name from the player's PC packs first (for `SS_L1` 179 of 202 names exist in some PC pack); the rest decoded and written as RGBA8 (19 track textures for SS, plus the stopwatch textures for Clockbuster). Checked on all 15 courses against the PC packs |
| Models (`.gx`) | shape version 0x602: interleaved quantised GE vertices (vertex type per shape), mostly triangle strips, `sceGuDrawArray` | shape version 0x601: separate float arrays, unindexed triangle lists (`glDrawArrays`) | **Implemented** (`ConvertModelsToPc`, [FORMATS.md](FORMATS.md#models)): GE vertices decoded (16-bit positions back to the source value within half a step), strips unstripped, PC float arrays written; skinned meshes get the PC's one bone per vertex; a PC mesh of the same model, material and vertex count from the player's PC packs is taken instead; shadow volumes only exist that way. In 11 of 15 courses the PSP also splits the scenery into different models |
| Collision | same format (grid + BSP nodes) | same | **Copied byte for byte**: identical to the PC in 9 of 15 courses, a few cells edited in 4, rebuilt in GM / RM |
| Nav, AI paths, triggers, level scripts, motion tracks, shader defs | same engine structures, 32-bit LE | same | **Kept in place**: the conversion only appends to the data section, so no pointer moves and no fix-ups (79–93 % of the paired objects are byte-identical between the versions; the level header differs only in the PC tool's uninitialised bytes) |
| Localised strings | pointers to keys, resolved at load from `LOC/PMR.*` (header words 20 / 21, `DataPack_Base::Localize` 0x00116E38) | the text itself | **Implemented**: resolved at conversion with `PMR.eng` (its texts are the PC's, `{` button marks included) |
| Level sound effects | PlayStation ADPCM frames, one leading silent frame | 16-bit PCM | **Implemented**: decoded (`DecodePsAdpcm`), the silent frame dropped; a PC sound with the same samples (same length within one frame, correlation ≥ 0.97) is taken instead (about 80 % of the L2 sounds) |
| Music | – | `Subterra.ogg` is already on PC | nothing |

**Validation oracle:** 15 courses exist in both formats (PSP `*_L1.xpp` and PC `*_l1.xpc`).
Converting a PSP L1 pack and comparing it with the player's PC L1 pack of the same course
(resource lists, script blocks, collision, model vertex counts) tests every converter stage on
real data before SS or the L2 packs are trusted. This comparison runs on the player's machine
(`pmr_content course-oracle <psp> <pc> --pc <dir> --loc <PMR.eng>`; no data in CI; the geometry
is decoded from the PSP, the PC packs give only textures and shadows). All 15 courses:
every converted pack passes the PC structure check (`CheckPcPack`, which all 28 retail PC packs
pass too); 8,333 meshes of the models both versions have, paired by material block (the mesh order
differs), **590,547 of the 590,720 PC triangles (99.97 %) matched** vertex for vertex within half a
quantisation step with the same winding (100 % in 10 courses; the rest are a few zero-area PC
triangles), UVs within 0.007 (after whole-repeat shifts: the PSP stores UVs unsigned, so its tool
moved about a third of the triangles by whole texture repeats, which draws the same), colours and
skinning bones exact, normals within 0.98 except one PC model with broken normals
(`PMR_snowball`). Collision as copied: identical cells as listed in the table above.

**Clockbuster:** every PSP L2 pack is its L1 pack minus about 110 models (critters,
hazard rigs, letters) plus the two stopwatch models, with **byte-identical collision** (15 of 16
courses compared). The importer converts each L2 pack whole (its own placements and scripts) and
takes PC-quality data by name from the player's PC packs: the course's own `*_l1.xpc` first, so
the meshes, textures and sounds the PC has come from it (e.g. 398 of 418 meshes in FH_L2, 322 of
339 in MM_L2; fewer where the PSP split the scenery differently) and only the rest (stopwatches,
PSP-only splits) is decoded.

**Resolution:** the PSP textures that have no PC counterpart are PSP resolution (in CG, the PC
texture is larger than the PSP one for 108 of 230 shared names). Default: shown as converted,
bilinear filtered. An optional upscaler setting is possible later; no higher-resolution source of
those textures exists in any version.

### B2. Intro movie

Source: the PSP image's `movies/PSP/Intro.pmf` (PSMF: H.264 Main 480×272 at 29.97 fps, full range,
plus ATRAC3plus 44.1 kHz stereo, 65.8 s; `Intro2.pmf` is the same file). The GameCube
(`movies/NGC/Intro.thp`) and PS2 (`PMR/STREAMS/INTRO.PSS`) discs have higher-resolution versions,
but those copies are not supported sources. The PC's own boot progression
(`mcp.xpc`) already asks for movie `Intro`; the enhanced build adds a player behind **PSP
`FMVideo`** (the PC's `InitMovie` 0x0041C930 / `Heartbeat` 0x0041C940 do nothing today) so **PSP
`State_Movie`** plays it, skippable like every intro (2.5). The importer stores `Intro.pmf` and
converts it once with the **player's own FFmpeg** (found automatically on the `PATH` or in the usual
install folders; never shipped, bundled or downloaded) into `content/movie/Intro.pmrmovie`
(Motion JPEG + 16-bit PCM, about 33 MB), played by our own baseline JPEG decoder. Without FFmpeg
the item stays `pending-converter` silently (the setup screen does not show it) and the game
behaves like the PC original; the next import or game start that finds FFmpeg converts it.
Details: [MOVIE.md](MOVIE.md) (`movie/`, `import/MovieConvert.h`, hook set 16).

### B3. Text languages (optional)

Runtime `game/Language.h`, converter `content/convert/Language.h`, hook set
`hooks/19-languages.patch`. The PSP EU image has `LOC/PMR.eng|fre|ger|ita|spa` (`key = "text"`,
8-bit Windows-1252; 832 keys, Italian 831). The PC interface holds the English text itself and it
equals the PSP English for every translatable string, so the importer turns each language into a
table **English text -> translation** (`content/loc/<code>.lang`; one English text with several
translations, e.g. On = Activé / Oui: the most frequent, ties the first in PMR.eng order;
characters no PSP font has are replaced: … -> `...`, ’ -> `'`, œ -> `oe`, ° -> º, ù -> u). On the
retail files: French 623 entries (4 conflicts, 13 replaced characters), German 579 (4), Italian
614 (10, 3), Spanish 622 (2); of the 250 PC `Intrface.xpc` strings found in PMR.eng, 221 / 188 /
215 / 215 get a translation (the others read the same in that language). The as-is `PMR.*` copies
stay in `content/loc/`.

Text hook: `InterfaceObject::SetText` (0x0046E3A0) shows `LocalizeText(*src)`; the setting is
`[Content] Language` (English / French / German / Italian / Spanish), in the Options menu as code
variable `0xE030` (English plus the installed languages; Definitive mode only, Original mode is
always English). Text the PSP never had (the PC's own options) stays English.

Fonts: the PC sheets (256 x 256) have no accented cells; `FontManager::Add` lays out the
interface's character set (always charset 0, English) on the sheet. The PSP has the same fonts on
512 x 256 sheets with its sets' accented letters appended (style 0: + 2 blanks + 42, style 1: + 23;
`common/FontCells.h`). The importer reads the PSP `gShared.xpp` / `Intrface.xpp` (known files of
`PspLanguages`) and writes `content/fonts/<PC texture name>.font`: the decoded PSP sheet with the
PC's own cells of the English characters copied to their 512-wide positions (non-empty cells
1..58 of 32-pixel fonts, 1..90 of 25-pixel fonts), 9 sheets (Paccb, Paccb_HL, Paccb_green,
Paccb_blue, Pac_glow, Paccb_grey, Paccb_solid1, 25x25_bw, 25x25_bw1). At run time
`TextureManager::Load` (0x004BA420) registers a font texture with a converted sheet as that sheet
(**no pack is rewritten**: every PC level pack carries the fonts, a copy of each would be ~450 MB,
and the converted SS / L2 packs are covered too), and `FontManager::Add` gets a 0x100-entry map:
the PSP set with the accents on a 512-wide sheet, the accented letters' plain letters on any other
(unmapped characters would otherwise draw the `<` cell). The small fonts (Speed, Lap, Time, tiny,
debug) have digits only on both versions.

## Part C: content that needs imported data

### C1. Subterranean Speedway

- Packs: converted `SS_L1` and `SS_L2` (B1), found by the enhanced file lookup in `content/`
  (`common/Paths`, the extension → directory lookup of the pack loader, `ENH-HOOK: content-path`).
- Progression: the race / cup lists come from the progression pack (`mcp`). The PC's `mcp.xpc` has
  no SS entries; the PSP's adds SS as the Classic Cup's second race, the Rally Cup's 14th race,
  and to the single-race, time-trial and clockbuster lists. The importer converts `mcp.xpp` (the
  same container; it holds world names and sequence records) and the
  enhanced build loads it instead of `mcp.xpc` in `Definitive` mode.
- Menus: A1 allow-list entries for the PSP level-select worlds and Classic layout (the
  level-select picture is already in `Intrface.xpc`).
- Unlocks: level 15 and the Classic Cup follow the definitive unlock rules (`game/Unlocks.h`).
- Code audit: every PC loop over levels must run to 16 (the arrays are 16 already; any `< 15`
  bound is a bug for index 15).

### C2. Clockbuster

- Packs: 16 converted `*_L2` (B1). Game mode 10, the `ClockBuster` objective, results screen,
  medal thresholds (code variables `0x864`–`0x867`), save slots and the `*_L2` progression already
  exist on PC.
- Menu: `i_4_Clockbuster_(PSP)` added to the A1 allow-list once the packs are present.
- Unlocks: the PSP clockbuster level chain (code variable `0x826` block, PSP
  0x00018900–0x00018A0C) is in the definitive unlock rules. The PSP Nightmare rule (gold in all letter hunt and
  clockbuster levels) is not enabled: Nightmare keeps the PC rule.

## Unlocks and installed content

Every unlock stays achievable with whatever content is installed, and adding content later never
takes anything away. Module: `game/Unlocks.h`
(`Unlocks::Evaluate(profile, contentSet)`, `Apply`), unit tests in `tests/test_import.cpp` for PC
only, PC + PSP, PSP added later, content removed again, Original mode and pending converters.

- **Evaluated against the installed content set** (`Content::Current()`, from the manifest). A
  level whose pack is missing is neither unlocked nor required.
- **Cups:** the game stores one award per cup and difficulty (`0x80F`); the races of a cup come
  from the progression pack in use (PC `mcp.xpc`: Classic 3 / Rally 15; the converted PSP
  `mcp.xpp`: 4 / 16, only with Subterranean Speedway installed). So "gold in all five cups" counts
  only races that exist, and a cup won before Subterranean Speedway was installed stays won.
- **Rules are state-based:** each reads only values the profile keeps (cup awards, lock
  states), so the check run again after the player adds the PSP image unlocks at once what the
  new content makes reachable (Subterranean Speedway joins when the Watermelon Cup trigger is
  already in the profile; the clockbuster levels of cups already won open).
- **Never re-lock:** `Evaluate` returns only "locked → just unlocked" changes; removing content
  (a manifest without the PSP items) locks nothing again, the entries are just hidden.

| Rule (Definitive mode) | Source (C) | With PC data only | With the PSP image |
| --- | --- | --- | --- |
| Mappy (16): cups 1–5 gold on Normal; Mr. Driller (14): on Hard | PSP 0x00018B1C–0x00018DC4 | yes | yes |
| Race level 15 (SS) opens with levels 12–14 (Watermelon gold; state form: once level 12 is open) | PSP 0x00018384–0x000183F8 sets 12–15; PC 12–14 | – (not installed) | yes |
| Time trial / letter hunt / clockbuster levels 8–11 when cups 1 and 2 have a gold, 12–15 when cup 3 has one (`0x803` = gold awards of the cup) | PSP 0x00018450–0x00018B18; PC: time trial only, 8–11 / 12–14 | letter hunt 8–14, time trial 8–14 | + level 15, clockbuster 8–15 |
| Nightmare (`0x831` 3): Rally gold on Hard (PC rule; the PSP's extra letter hunt / clockbuster golds are not required) | PC `w1_00419A40.cpp` (PSP rule behind `0x258 == 4`, kept off), PSP 0x0001A0A8 | PC rule | PC rule |

Save data stays the original 0x1280-byte PC profile ([below](#save-data)). New profiles start with
the PC's locks (`SetMemcardDefaults` 0x00410210: levels 8–15 locked in every mode, karts 3, 13–16,
Nightmare). Hook use: [setup/README.md](../setup/README.md#unlocks-and-installed-content).

## Save data

The PC profile (0x1280 bytes, CRC header) already holds 16 levels, 17 characters, 6 battle
levels and 16 letter-hunt / clockbuster records, so **no format change**. A profile written by the
enhanced build in `Definitive` mode loads in the original exe: Mappy and Mr. Driller read as
locked there again (the original clamp), SS and the L2 records are simply unused. Nothing goes to
a side file except the content mode itself (`enhancements.ini`). PSP saves are not imported.

## What cannot work

- **PSP ad hoc wireless play.** The PSP uses Sony's RTIME library over PSP ad hoc
  (`sceNetAdhoc` / `sceNetAdhocctl`, PSP radio). A PC cannot join PSP ad hoc games, and the
  enhanced build drops the Sony SDK (network calls return "no network").
  The PSP's Network Play menu entry stays hidden. A LAN / online mode under the game's own
  `sbinet` layer is a separate, optional project.
- **Game Sharing** did not exist in the PSP version (no game-sharing calls are imported), so there
  is nothing to port.
- **Higher-resolution art** for SS-only and stopwatch textures: no version has it.
- **Cut content** (Mirror cups, Super / Ultra Cup, the prototype's Dark Factory arena): names
  only, no data on any disc; not added (principle 5).

## Hooks

| Hook | Location (decomp) | Address | Part |
| --- | --- | --- | --- |
| `platform-branch` | **PSP `InterfaceManager_Process::CheckConditions`** (`src/PMR/big12/ScriptMgr_EvalPart.cpp`) and `ValueCheck` (`src/PMR/range2/unit_00450000.cpp`), the page variable bound to code variable `0x258` (patch 18) | 0x00455CE0, 0x00456230 | A1 |
| `character-lock` | **PSP `GameSettings_Process_Game::SetCodeVariable_Internal`**, case `0x82E`, `src/PMR/agents/m1_004108C0.cpp` (patch 12) | 0x004108C0 | A2 |
| `psp-unlocks` | after the cup-gold block of **PSP `State_Game::Heartbeat`**, `src/PMR/agents/w1_00419A40.cpp` (patch 12; the rules in `game/Unlocks.h`) | 0x00419A40 | A2, A4, C1, C2 |
| `cpu-roster` | CPU kart choice in **PSP `State_ProgressionManager::LoadWorldProcess`** state 7, `src/PMR/agents/r11_gs.cpp` (patch 11) | 0x0041C9F0 | – |
| `content-path` | pack file lookup (`OpenFile_475000`, patch 01): SS_L1, the installed *_L2 and, with SS, the converted `mcp.xpc` from `content/packs` (`Content::UsesConvertedPack`); this also covers the progression pack, which is opened by name like any pack | 0x00475000 | C1, C2 |
| `content-unlocks` | `State_Game::Heartbeat` after a gold (patch 12) and `GameSettings_Process::LoadProfile` (patch 17): `Unlocks::Evaluate` through `hooks::ApplyContentUnlocks` | 0x00419A40, 0x004455F0 | A2, A4, C1, C2 |
| `languages` | `InterfaceObject::SetText` (`src/BSLibs/Engine/Processes/InterfaceObject.cpp`), `Gfx::FontManager::Add` (`src/BSLibs/Display/FontManager.cpp`), `Gfx::TextureManager::Load` (`src/BSLibs/Display/TextureManager.cpp`) (patch 19) | 0x0046E3A0, 0x004BE030, 0x004BA420 | B3 |
| `movie-player` | **PSP `FMVideo`** `InitMovie` / `Heartbeat`, and the `ReleaseMovie` call in `State_Movie::Heartbeat` (patch 16) | 0x0041C930 / 0x0041C940 / 0x0041C7C0 | B2 |

Each is `#ifdef PMR_ENHANCED` with the original code in `#else`; the matching build is unchanged.

## Rules

- **Nightmare unlock always uses the PC rule**, whatever content is installed (adding PSP content never makes an unlock harder).
- **Sources:** a PC copy is required (the base game); an optional PSP image adds the PSP extras
  (Subterranean Speedway, Clockbuster courses, PSP languages, and the intro movie from `Intro.pmf` / `Intro2.pmf`).
  **GameCube and PS2 images are not supported** (their only extra is the same intro movie); no whole-game
  console converters.
