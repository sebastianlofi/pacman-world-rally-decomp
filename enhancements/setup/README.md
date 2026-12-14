# "Add your game": first launch, importer and the content query API

Packaging, first launch and the importer. Public releases
ship **no game data**: one program file per platform ([packaging/README.md](../packaging/README.md)).
On first launch the player adds their own copy once; every later launch starts the game directly.

```
start ─► DecideLaunch(user data)            import/Importer.h
          │ no manifest / no PC data / PC files gone
          ├──► setup screen ─► RunImport ─► manifest ─┐   setup/SetupScreen.h
          │ manifest present                           │
          └────────────────────────────────────────────┴─► ReconvertPending, Content::SetCurrent ─► game
```

Code: `setup/` (screen, first-launch flow, the stand-in `PMR` program), `import/` (identification,
pipeline, manifest, known releases; CLI `pmr_import`), `game/Content` and `game/Unlocks` (what the
hooks query), `content/Sha256`, `content/Zip`, `content/CdImage` (new readers). Build:
`setup.cmake`. Tests: `tests/test_import.cpp`, `tests/test_setup.cpp` (synthetic data only).

## Contents

- [The setup screen](#the-setup-screen)
- [What the player can give it](#what-the-player-can-give-it)
- [Identification and hashes](#identification-and-hashes)
- [Import pipeline and the user-data folder](#import-pipeline-and-the-user-data-folder)
- [The manifest](#the-manifest)
- [Content query API for the hooks](#content-query-api-for-the-hooks)
- [Unlocks and installed content](#unlocks-and-installed-content)
- [Converters](#converters)
- [Manage game content (Options)](#manage-game-content-options)
- [First launch in the game's start-up](#first-launch-in-the-games-start-up)

## The setup screen

Its own window (SDL3 renderer; lettering in our bubble font, setup/BubbleFont.h: the game's menu
letters redrawn as our own smooth vector outlines, so no game file is read or shipped; our own text,
shapes and colours), 720×460 logical, scaled to the window (HiDPI aware). Two
slots: **PC (required)** and **PSP (optional)** (GameCube and PS2 copies are not supported). Each has *Choose folder* / *Choose file*
(`SDL_ShowOpenFolderDialog` / `SDL_ShowOpenFileDialog`) and *Remove*; anything dropped on the
window (`SDL_EVENT_DROP_FILE`, files and folders) is identified and put in the slot of the
platform it turns out to be. A GameCube or PS2 copy gets no slot: the screen shows "GameCube and
PS2 copies aren't supported; add your PC copy, and optionally a PSP copy for the extras."
Identification runs on a worker thread ("Checking..."). Each slot shows what was found (green: known version; amber: the file set is
complete but files differ from the known version; red: the error) and **what it adds**; items
that are imported now but still need a converter are marked `*` ("imported now, playable once a
later version of this program converts it"). The intro movie is the exception: it is converted
with the player's own FFmpeg when one is installed (below), and when none is found the screen does
not mention the movie or FFmpeg at all: no line, no hint, no prompt.

*Import and play* is enabled once the PC data is there (or was imported before). The import runs
on a worker thread with a progress bar (bytes, current file) and *Cancel*; a cancelled or failed
import changes nothing. The result page lists every content item as installed (`+`), imported and
waiting for a converter (`~`) or not added (`-`), plus warnings; an item waiting for a program the
player does not have (the intro movie without FFmpeg) is left out of the list
(`import::WaitsForMissingProgram`, `SetupScreen::Hidden`). Keyboard: arrows / Tab move,
Enter / Space press, Esc backs out (cancel / back / quit). Gamepad: d-pad, A, B (Steam Deck style
use without a mouse).

What each source unlocks (the screen's text, from `UnlocksFor` and the item titles):

| Source | Adds |
| --- | --- |
| PC data (required) | the game, plus Mappy and Mr. Driller as playable racers, two more battle arenas, Letter Hunt, the Challenges menu (content/README.md Part A: already in the PC data) |
| PSP image | Subterranean Speedway, Classic Cup with 4 races / Rally Cup with 16 (PSP progression), Clockbuster, French / German / Italian / Spanish text, the intro movie |

## What the player can give it

`import::Identify(path)` (import/Sources.h) accepts:

| Platform | Forms |
| --- | --- |
| PC | the install folder (files at its root or in `Data/`, the launcher's layout); any copy of the game folder (also the flat copies found in download archives, extra files next to the game files are ignored); the PC disc mounted or copied, or as `.iso`, `.bin`/`.img` (raw 2352-byte sectors) with or without its `.cue`; a `.zip` or `.7z` holding the folder or the disc image; the disc's `Setup.exe` / `Play.exe` / `PMR.exe` (its folder is used) |
| PSP | `.iso`, `.cso`, either inside `.7z` / `.zip`, or an extracted folder with `PSP_GAME/` |

**GameCube and PS2 copies are refused** (`kUnsupportedConsoleMessage`, import/Sources.h): their disc
images (told by the disc itself: PS2 `SYSTEM.CNF`, GameCube header magic; `.iso`, `.gcm`, `.ciso`,
also inside `.7z` / `.zip`) and extracted folders (their `.xgc` / `.xps` packs, `movies/NGC/Intro.thp`,
`PMR/STREAMS/INTRO.PSS`). Their only extra was the intro movie, which the PSP image has too. The
disc and pack readers for them stay in `content/` (the `pmr_content` tools, the glyph research of
input/GLYPHS.md, and the detection above use them).

**The PC "installer".** The retail disc's `Setup.exe` only copies the game folder: the launcher
(`Play.exe`) says installing "is not required" and runs `<InstallDirectory>\PMR.exe` from the
registry key `HKLM\SOFTWARE\NAMCO BANDAI Games\Pac-Man World Rally`, so the game files are
uncompressed on the disc and the disc (or its image) is a complete source. Packages whose files
*are* compressed (InstallShield cabinets `data1.cab` / `.hdr`, `.msi`, Inno Setup, NSIS) are
recognised and refused with "install the game with it first, then choose the installed game
folder". Nothing is ever downloaded.

The download-archive form of the PC release was not available to check (we never download); it is
handled by file set, whatever the folder layout, as long as the files are not compressed inside
an installer.

## Identification and hashes

`import/KnownReleases.cpp` + `KnownReleasesData.inc` (written by `import/gen_known_releases.py`
from the maintainer's own copies: **sizes and SHA-256 only**). Each release has an
anchor file (found at any depth; the shallowest match gives the data root) and a file list with a
role: `Copy` (imported) or `Identify` (hashed only).

| Release | Disc id | Files | Notes |
| --- | --- | --- | --- |
| `pc-retail`: Windows, 2006 retail | – | 28 packs (`*.xpc`), 19 streams (`streams/Win32/*.ogg`) copied; `PMR.exe` identify-only, SHA-256 `a017c5ec…3f4c` (as `config/build.json`) | anchor `Intrface.xpc` |
| `psp-eu-1.03`: PSP Europe v1.03 | `ULES-00705` | `SS_L1`, 16 `*_L2`, `mcp.xpp`, `Kart.xpp` (button art), `movies/PSP/Intro.pmf`, `LOC/PMR.*` (5) | anchor `PSP_GAME/USRDIR/mcp.xpp`; `movies/PSP/Intro2.pmf` is byte-identical to `Intro.pmf` (same size and SHA-256 `ca8cf51c…2a5b7`), so only `Intro.pmf` is imported |

Identify compares names and sizes (fast). The import hashes every file while copying it: all
known hashes equal → `verified`; complete but some files differ → imported anyway, `unverified`,
with a warning naming them; only sizes known → `size-only`. A PC copy must have every `Copy`
file; the PSP copy is an optional extra, whatever subset is present is used. Other PSP releases
(other disc ids) are taken by the same file layout and reported as "another release of the
game".

## Import pipeline and the user-data folder

`import::RunImport(paths, sources, observer, cancel)`: one source per platform (the last one
given wins; PC first). Refuses PSP-only imports when no PC data was ever imported. Checks
free space first. Each source is copied (and hashed) into `<dir>.partial` and renamed into place
when complete; the manifest is written last (temp file + rename). Re-running adds to what is
there: PC data is replaced only when a new PC source is given.

User data = `SDL_GetPrefPath("", "Pac-Man World Rally")` (the runtime's `IPlatform::UserDataPath()`;
`PMR_USER_DATA` overrides it): macOS `~/Library/Application Support/Pac-Man World Rally/`, Windows
`%APPDATA%\Pac-Man World Rally\`, Linux `$XDG_DATA_HOME` (default `~/.local/share`)`/Pac-Man World Rally/`.
Everything the game writes goes there too (not the documents folder). The game
builds `<save root>\Pac-Man World Rally\Settings.ini` and `<save root>\Pac-Man World Rally\<profile>\*.sav`,
so the save root handed to it (hook `save-root`, `CSIDL_PERSONAL` in the native builds) is the user data
folder's parent (`common/Paths.h` `SaveLayoutFor`); a `PMR_USER_DATA` folder with another name keeps the
game's files in its own `Pac-Man World Rally` subfolder. First start: if the user data folder has no
Settings.ini / save and `<Documents>/Pac-Man World Rally` (the original game's folder, and earlier enhanced
runs') has, its files are **copied** over (`MigrateSaves`; nothing is moved or deleted).

```
Settings.ini                the game's settings (written from enhancements.ini at start-up)
enhancements.ini            the enhancement settings
<profile>/                  the game's save profiles (e.g. "Profile 1/*.sav")
game/                       PC data as is (packs at the root, streams/Win32/*.ogg): the game's data root
content/manifest.ini        what was imported
content/source/psp/         the PSP files read, kept as originals (disc paths), for later converters
content/packs/              converted packs (PC format) for the content-path hook
content/loc/                PSP text tables (as is) + <code>.lang (English text -> translation)
content/fonts/              font sheets with the PSP's accented letters (<PC texture>.font)
content/movie/              the converted intro movie
```

Measured on this Mac with the player's own copies (not in the repository): PC folder + PSP `.7z`
(+ a PS2 `.iso`, since dropped) in 12.6 s; PC and PSP `verified`.

## The manifest

`content/manifest.ini` (INI, `common/Ini`): `[Manifest] Format, Importer, Updated`; `[Items]` one
status per content item (`ready`, `pending-converter`, `failed`, `missing`); `[Levels]
Clockbuster00..15`; per source `[Source.PC|PSP] Path, Container, Release, GameId,
Verification` and `[Files.<p>] <path> = <size> <sha256>` (other `Source.*` sections are ignored); `[Notes]` why an item is not ready.
Deleting the file brings the setup screen back.

## Content query API for the hooks

`game/Content.h` (pmr_enh_core, no SDL):

```cpp
if (pmr::enh::Content::Has(pmr::enh::ContentItem::SubterraneanSpeedway)) ...   // files ready
Content::Available(item, hooks::DefinitiveContent())   // and [Content] Mode = Definitive
Content::HasRaceLevel(15), Content::HasClockbusterLevel(level)
Content::Current().ClassicCupRaces() / RallyCupRaces()   // 3 / 15 or 4 / 16
```

Items: `PcBase`, `Mappy`, `MrDriller`, `BattleArenas`, `LetterHunt`, `ChallengesMenu` (Part A, with
the PC data), `SubterraneanSpeedway`, `PspProgression`, `Clockbuster` (any level; per level
`HasClockbusterLevel`), `PspLanguages`, `IntroMovie`, `PspButtonArt`. `Has` is true only for `Ready`: pending and
failed items stay hidden. Which interface elements need which item: `game/PlatformBranch.h` (the `platform-branch` hook,
patch 18, shows a PSP-branch element only when its content is available). Clockbuster level lists skip levels without `HasClockbusterLevel`.

## Unlocks and installed content

Requirement: every unlock stays achievable with whatever content is installed, and adding content
later takes nothing away. `game/Unlocks.h`: `Unlocks::Evaluate(profile, contentSet)` returns the
"locked → just unlocked" changes the definitive rules allow; `Apply` performs them and never
re-locks. Rules are **state-based** (they read the cup awards and lock states the 0x1280-byte PC
profile keeps), so running the same check after content is added unlocks what the
new content makes reachable. Details and addresses are in the header and in
[content/README.md](../content/README.md#unlocks-and-installed-content). Tests cover PC only, PC +
PSP, PSP added later, content removed again, Original mode and pending converters.

Hook use (`psp-unlocks`, after the PC unlock block of `State_Game::Heartbeat` 0x00419A40, and once
after loading a profile): fill an `Unlocks::Profile` from `GetCodeVariable` (0x80F, 0x82E, 0x830,
0x813, 0x820, 0x826, 0x831), call `Evaluate(p, Content::Current(),
hooks::DefinitiveContent())`, and `SetCodeVariable(a.codeVar, a.index, 2, 0, 0, 0)` for each
action. Patch 12's inline Mappy / Mr. Driller block becomes this call (follow-up for the hook
owner). **Nightmare needs no hook:** it is always the PC rule (Rally Cup gold on Hard, user
decision), which the PC code at the end of the same block already applies while code variable
`0x258` reads 0 there (its `tracks == 4` branch is the PSP rule and must stay off: `platform-branch`
answers 4 only inside interface evaluation). `Evaluate` returns the same Nightmare unlock
(`Unlocks::NightmareConditionMet(profile)`), so applying its actions after loading a profile is
harmless.

## Converters

`import::FindConverter / SetConverter / ReconvertPending`: each item that needs a conversion has a
slot; an empty slot leaves the item `pending-converter` with a note. At every start the game runs
`ReconvertPending` (setup/FirstLaunch.cpp `LoadContent`): a newer program with a converter turns
the stored originals into content without the disc.

| Item | Input (stored) | Converter | Status |
| --- | --- | --- | --- |
| `PspLanguages` | `LOC/PMR.*`, `gShared.xpp`, `Intrface.xpp` | copy to `content/loc/`, text tables `<code>.lang`, font sheets in `content/fonts/` (`content/convert/Language.h`) | **done** |
| `SubterraneanSpeedway` | `SS_L1.xpp` | PSP → PC course pack `content/packs/SS_L1.xpc` (`ConvertCoursePack`, [content/convert/Course.h](../content/convert/Course.h), content/README.md B1); textures / models / sounds from the PC packs in `game/` where they are the same, the rest decoded; must pass `CheckPcPack` | **done** |
| `Clockbuster` (per level) | `*_L2.xpp` (+ the PC packs in `game/`) | the same converter → `content/packs/XX_L2.xpc` (SS_L2 is level 15) | **done** |
| `PspProgression` | `mcp.xpp` | `ConvertProgressionPack` ([content/convert/Progression.h](../content/convert/Progression.h), C1): the container conversion → `content/packs/mcp.xpc`, which must name only the PC progression's packs plus SS_L1 / SS_L2; the game uses it only with Subterranean Speedway installed | **done** |
| `IntroMovie` | PSP `movies/PSP/Intro.pmf` (`Intro2.pmf` is the same file) | `ConvertIntroMovie` ([import/MovieConvert.h](../import/MovieConvert.h), content/MOVIE.md): our demuxer, then the **player's own FFmpeg** (found automatically) → `content/movie/Intro.pmrmovie` (Motion JPEG + PCM, about 33 MB, about 1 s) | **done** (needs FFmpeg on the player's computer; without it the item stays pending, silently) |
| `PspButtonArt` | PSP `Kart.xpp` | checks that its Cross / Circle / Triangle decode; used by the glyph step | **done** |

After the converters every import builds the **button glyphs** (`RebuildGlyphs`,
[input/GlyphGen.h](../input/GlyphGen.h), [input/GLYPHS.md](../input/GLYPHS.md)): `glyphs/` in the
user-data folder from the PC `Intrface.xpc` / `gShared.xpc` (and the PSP's `Kart.xpp` when
`PspButtonArt` is ready). A failure is a warning, not an import error. `pmr_import glyphs
<user-data-dir>` rebuilds them.

A converter is `bool fn(const ConvertJob&, std::string* error)`; `job.inputs` are the stored
files, output goes under `paths->PacksDir()` / `MovieDir()`; `job.observer` / `job.cancel` carry the
import's progress bar and *Cancel* (a cancelled conversion leaves the item as it was). A slot may
also have a readiness check (`ConverterReadyFn`): the movie's is "a usable FFmpeg was found". While
it says no, the item stays `pending-converter` with the note `FFmpeg not found; ...` in the
manifest, no warning, and the setup screen leaves it out; every later import and every game start
(`LoadContent`) looks again, so installing FFmpeg is all the player has to do. `pmr_import reconvert
<user-data-dir>` runs the same step from the command line.

**FFmpeg** is never shipped, bundled or downloaded by us. The importer looks for the `ffmpeg`
program in every `PATH` folder, then in the usual install folders (macOS: `/opt/homebrew/bin`,
`/usr/local/bin`, `/opt/local/bin`, because a program started from Finder has a short `PATH`;
Linux: `/usr/bin`, `/usr/local/bin`, Linuxbrew, `~/.local/bin`, `~/bin`, `/snap/bin`; Windows:
WinGet's `Links` and portable packages, Scoop, Chocolatey, `Program Files\ffmpeg\bin`,
`C:\ffmpeg\bin`), and accepts the first that runs, says `ffmpeg version` and lists the H.264 and
ATRAC3plus decoders and the Motion JPEG and PCM encoders (`ffmpeg -codecs`). There is no setting
and no file picker for it. It runs as a separate program (`import/Process.h`:
`posix_spawn`, Windows `CreateProcessW` without a console window), so its licence does not reach
our build. The course converter takes about a
second per pack (17 packs, about 280 MB of PC packs in `content/packs/`; the free-space check of
`RunImport` counts four times the PSP size of the course packs for them).

## Manage game content (Options)

`setup::ManageGameContent(userData)` opens the screen in Manage mode (shows what was imported,
adds a PSP copy later, *Back to game*), then reloads the content set (`Content::SetCurrent`). The
PMR program also takes `--setup` (or `PMR_SETUP=1`).

In the game: Options -> Enhancements -> **Game Files** (front end only; on the hub the button takes
the controller row). It sets the enhancement code `0xE031` (`options::kManageContent`, game/OptionsMenu.h),
whose `HandleSet` raises `Pending::manageContent`; the frame loop (platform/sdl3/RuntimeSDL3.cpp
`ManageContent`) pauses the audio, hides the game window, runs the screen, sets the content root
again (so newly installed PSP languages and font sheets are read) and brings the window back. An
import from Manage mode adds to the existing manifest (`RunImport` loads it first), so the PC data
stays as it is.

## First launch in the game's start-up

`hooks::Startup` (platform/sdl3/RuntimeSDL3.cpp): `GameDir` in `enhancements.ini` or
`PMR_GAME_DIR` (developer use) skip the setup screen (content = manifest if any, else the PC data
alone); otherwise `setup::RunFirstLaunch(UserDataPath(), cmdLine)` runs the flow above and the
game's data root is `<user data>/game`. The working folder and the program's own folder are no
longer probed for game data: the packaged Windows program is itself named `PMR.exe`, which
`IsGameDataDir` would take for an install. The `PMR` target (`setup/main.cpp`) is the setup
program alone: it runs the same flow and reports where the data is.

## Other PC releases

None known besides the 2006 retail one; a different PC copy imports as `unverified`.
