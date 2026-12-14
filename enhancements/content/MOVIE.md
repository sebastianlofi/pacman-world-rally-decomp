# Intro movie: the PSP file and how the enhanced build plays it

Part B2 of [README.md](README.md). The intro movie comes only from the player's own PSP image
(`PSP_GAME/USRDIR/movies/PSP/Intro.pmf`; `Intro2.pmf` is byte-identical). It plays at boot, any
button skips it, and nothing from the game ships. This file holds facts about the file and the
playback design; it contains no game data.

In short: the importer converts the movie once with the **player's own FFmpeg** into our own movie
file (Motion JPEG + PCM), and our own baseline JPEG decoder plays it in the game (hook set 16). Its
sound follows the Music volume setting.

## Contents

- [Design](#design)
- [The file](#the-file)
- [How the game plays it](#how-the-game-plays-it)
- [Decoding options](#decoding-options)
- [Conversion](#conversion)
- [The converted movie file](#the-converted-movie-file)
- [Sound start](#sound-start)
- [Our JPEG decoder](#our-jpeg-decoder)
- [What is implemented](#what-is-implemented)

## Design

**Convert once, at import time, with the player's own FFmpeg program; play the result with our
own code** (option A below).

1. Our demuxer (`movie/Psmf.h`) splits `Intro.pmf` into an H.264 Annex B stream and the
   ATRAC3plus audio in a RIFF wrapper (`MakeAtrac3PlusWav`). This step is needed with any
   FFmpeg-based route: FFmpeg's own MPEG-PS demuxer does not see the PSMF audio at all
   (`ffprobe Intro.pmf` lists only the video stream; the PSMF sub-stream id 0x00 in private
   stream 1 is not one it knows).
2. The importer runs the player's `ffmpeg` program twice: pictures to Motion JPEG (baseline, 4:2:0,
   full range as the source, `-q:v 3`), sound to 16-bit PCM. **FFmpeg is never shipped, bundled or
   downloaded by us**; it is looked up automatically on the player's computer (the `PATH`, then the
   usual install folders of the OS; setup/README.md "Converters") and runs as a separate program,
   so its licence (LGPL / GPL, depending on how the player's copy was built) does not reach our
   build, and no H.264 or ATRAC3plus decoder is distributed by us.
3. The result is one file, `content/movie/Intro.pmrmovie` (our own format, [below](#the-converted-movie-file)):
   33.3 MB (21.7 MB pictures + 11.6 MB sound), made in about 1 s.
4. The enhanced build decodes it with **our own baseline JPEG decoder** (`movie/Jpeg.h`, about 600
   lines, MIT like the rest of `enhancements/`; baseline JPEG is patent-free) behind
   `IMovieDecoder` (`movie/MovieFile.h`). No third-party code is added.
5. **Without FFmpeg nothing is said**: no prompt, no file picker, no hint, and the
   setup screen does not list the movie at all. The item stays `pending-converter` (manifest note
   `FFmpeg not found; ...`), the game behaves as the PC original (no movie), and the next import or
   game start that finds FFmpeg converts it.

## The file

Checked with `pmr_movie info` on the player's PSP EU v1.03 copy (9,449,472 bytes, SHA-256
`ca8cf51c…2a5b7`; extracted to scratch, deleted after). All header words big-endian.

| Field | Value |
| --- | --- |
| Magic / version | `PSMF`, `0014` |
| Stream data | offset 0x800, 9,447,424 bytes (the rest of the file) |
| Presentation | 90,000 .. 5,996,901 (90 kHz) = 1 s start, 65.63 s; end = start + 1,967 × 3003 |
| Streams (0x80 = 2) | 0xE0: AVC, 30 × 17 macroblocks = 480 × 272, empty EP map; 0xBD / 0x00: ATRAC3plus, 2 channels, rate code 2 (44.1 kHz) |
| Program stream | MPEG-2 PS: 4,613 packs; 4,084 video PES, 529 audio PES, 45 padding, 40 private stream 2 (0x1BF), 40 system headers |
| Video | H.264 **Main** profile, level 2.1, **CABAC**, 4:2:0 8-bit, `pic_order_cnt_type` 2 (no reordering: decode order = display order), 1 reference frame, I and P slices only; VUI: **full range**, 240000 / (2 × 4004) = **29.97 fps**, SAR 1:1; 1,967 pictures, 152 IDR, an AUD before every picture, SPS / PPS repeated 40 times |
| Video timestamps | 142 PES carry PTS (+ DTS = PTS − 3003); all lie on the 3003-tick grid, so the interpolated times are exact |
| Audio | ATRAC3plus, 44.1 kHz stereo, codec parameters `28 5C` (744-byte frames + 8-byte `0F D0 28 5C 00 00 00 00` header) = 128.2 kbit/s; 1,416 frames of 2048 samples = 65.76 s |
| Audio PES | payload starts with 4 bytes: sub-stream id 0x00, 0x00, 16-bit offset of the first frame that starts in this packet; 528 PES carry PTS, all on the 4179.6-tick frame grid |
| A/V offset | first audio PTS 85,069, first picture 90,000: the sound starts 4,931 ticks (54.8 ms) before the first picture (`MovieInfo::audioOffsetUs`) |

## How the game plays it

- Both progression packs list the movie: the PC's `mcp.xpc` boot sequence is `Autosave`,
  `Intrface`, `Intrface`, **`Intro`**, `Intrface`, `loading` (the PSP's `mcp.xpp` the same). A
  progression step of type 0 calls **PSP `GameSettings_Process::SetMovieToPlay`** (0x00444640,
  `src/PMR/agents/r11_gs.cpp`) and switches to **PSP `State_Movie`**. The PC exe also has the path
  string `movies\Win32` (next to `movies/PSP`, `movies\NGC`). So the PC already asks for "Intro"
  at the original's place in the boot sequence; only the player is missing.
- **PSP `State_Movie::Heartbeat`** (0x0041C7C0) calls **PSP `FMVideo`** through its vtable
  (0x004FC408): slot 1 `InitMovie(const char* name, float, Gfx::DisplayScale, int)`, slot 2
  `ReleaseMovie()`, slot 3 `Pause(bool)`, slot 4 `Heartbeat()` (`InitMovie` / `ReleaseMovie` of
  `FMVideo` and `FMVideo_PSP` are named in `PMR_PSPwSYM.prx`; the slot list is the decomp's
  `b2_00414000.cpp`). `Heartbeat` results 0 and 3 are "no movie running"; the PC base
  returns 3 at once. The state skips with Interface Accept after 10 frames, and the round-43
  `movie-skip` hook (`hooks/09-intro-skip.patch`) adds any key or button; the skip calls
  `ReleaseMovie`.
- Hook (`movie-player`, `hooks/16-movie-player.patch`): the singleton
  `gFMVideo` (0x0080AC8C) becomes an `FMVideo` subclass forwarding to `movie::EnhancedFMVideo`;
  `InitMovie("Intro", …)` opens `content/movie/` (any name is looked up the same way; an
  unknown or missing movie keeps the PC behaviour: `InitMovie` true, `Heartbeat` 3).
- Drawing in the game: the window belongs to the SDL_GPU renderer (`gfx/`, GL 1.x emulation), so
  an `SDL_Renderer` cannot draw into it. The in-game output converts each picture with
  `movie/Yuv.h` (BT.601, full range) and draws a letterboxed textured quad through the GL entry
  points in the render pass. State_Movie runs the game's processes without rendering (the PSP's
  `FMVideo` presents its own pictures; the PC never had a movie), so no frame is swapped while it
  waits: the hook's `MovieHeartbeat` presents the movie's frame itself, once per game frame (content log
  `movie ended: N pictures shown, M dropped, K frames presented`). `MovieOutputSDL3` / `PlayMovieSDL3` are for SDL_Renderer windows
  (tools, a boot-time player before the game opens its device) and test the shared logic.
- The PC's `Settings.ini` `Movies` value (`g_noMovies`, 0x0080DE7D) is read but unused by the
  original; the enhanced build keeps it so (any button skips; no "skip automatically" setting,
  game/IntroSkip.h).

## Decoding options

What each route needs for the two codecs. Sizes are for one platform; (I) = estimate.

| Option | H.264 | ATRAC3plus | Licence in our build | Size added | Patents | Effort | Verdict |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **A. Import-time conversion with the player's FFmpeg** (chosen) | player's FFmpeg, once | player's FFmpeg, once | none added (FFmpeg runs as a separate program, not shipped) | ~600 lines (JPEG decoder) | we distribute no AVC / ATRAC decoder | S–M | **chosen**; needs FFmpeg installed by the player |
| B. Bundle FFmpeg's libraries (libavcodec `h264` + `atrac3p`, libavutil) | libavcodec | libavcodec | LGPL 2.1+: dynamic library (or relinkable objects) and source offer; breaks the one-file packages | 2–4 MB (I) | an AVC decoder in our release falls under the AVC patent pool's terms | M | no |
| C. OS decoders at run time | macOS VideoToolbox, Windows Media Foundation (missing on Windows N without the Media Feature Pack), Linux: no guaranteed system decoder | **none on any OS** (AudioToolbox, Media Foundation and Linux have no ATRAC3plus decoder outside FFmpeg / GStreamer-libav) | platform code only | small | covered by the OS vendor | M per platform | no: no sound, three code paths |
| D. openh264 + a ported ATRAC3plus decoder | openh264 (BSD-2-Clause, Cisco); Main / CABAC decoding must be verified on this stream | the only public implementation is FFmpeg's (`atrac3plus*.c`, LGPL 2.1+; about 5,000 lines with tables (I)) | BSD + LGPL (the LGPL part as a separate dynamic library) | ~1 MB + ~0.3 MB (I) | Cisco's AVC patent coverage applies only to Cisco's own binaries, downloaded at run time (we may not download); a self-built openh264 has none | L | no |
| E. Our own H.264 and ATRAC3plus decoders | own | own | MIT | large | as B | XL (ATRAC3plus has no public specification) | no |

Option A variants:

- **Video target:** Motion JPEG (chosen, own decoder) or MPEG-1 (pl_mpeg, MIT). Measured on the player's copy (PSNR luma
  against FFmpeg's H.264 decode): Motion JPEG `-q:v 3` 21.7 MB 46.1 dB, `-q:v 5` 16.3 MB 43.6 dB;
  MPEG-1 `-q:v 2` 18.1 MB 46.4 dB after expanding MPEG-1's limited range (pl_mpeg, MIT, third-party);
  raw 4:2:0 385 MB. Motion JPEG keeps the source's full range, gives random access to every
  picture and needs no third-party code.
- **Sound target:** PCM16 (chosen; 11.6 MB, no new code, no second lossy step). A lossy re-encode
  (Vorbis, which `audio/Vorbis.h` already reads) would save about 10 MB but needs an encoder in
  the player's FFmpeg build (`libvorbis` is optional there) and adds a second lossy generation.
- **Without FFmpeg:** no fallback: the movie is simply not there, as on the PC.

## Conversion

`import/MovieConvert.h` (`ConvertIntroMovie`, the importer's `IntroMovie` slot; `pmr_movie convert`
runs the same code). Work files go to `content/movie/convert.partial/` and are removed; the movie
file is written as `Intro.pmrmovie.partial` and renamed when complete.

| Step | What |
| --- | --- |
| Find FFmpeg | `FindFFmpeg`: the candidates of `FFmpegCandidates` in order; the first that runs `ffmpeg -codecs` with the `ffmpeg version` banner and lists the `h264` and `atrac3p` decoders and the `mjpeg` and `pcm_s16le` encoders. Found once = remembered for the run; not found = looked for again at the next import / start. Readiness check of the converter slot (`IntroMovieConverterReady`) |
| Demux | `DemuxPsmf` → `video.h264` (Annex B) + `audio.at3` (RIFF, ATRAC3plus GUID, block align 744) |
| Pictures | `ffmpeg -nostdin -hide_banner -v error -y -progress progress.txt -f h264 -i video.h264 -map 0:v:0 -an -c:v mjpeg -q:v 3 -pix_fmt yuvj420p -f mjpeg video.mjpeg`; if that exits with an error, once more with `-pix_fmt yuv420p -color_range pc` (builds without the `yuvj` formats). The raw `mjpeg` muxer keeps every picture (no duplicates / drops: `frame=1967`, `dup_frames=0`, `drop_frames=0`). Progress: the newest `frame=` of the progress file, polled while FFmpeg runs |
| Sound | `ffmpeg ... -i audio.at3 -map 0:a:0 -vn -af asetpts=N/SR/TB -c:a pcm_s16le -ac 2 -ar 44100 -f s16le audio.pcm`. `asetpts` renumbers the timestamps: FFmpeg's RIFF demuxer hands two 744-byte frames per packet with the duration of one (2048), so without it the PCM muxer reports "non monotonically increasing dts" for every packet (harmless in FFmpeg 9, the PCM is the same, but older builds may drop data) |
| Checks | the Motion JPEG stream splits into exactly as many pictures as the PSMF has (`SplitJpegStream`), the first has the SPS's size, the first and last decode with our decoder; the PCM is between half and one frame more than frames × 2048 samples. Failures carry FFmpeg's last error lines, leave nothing behind, and mark the item `failed` (shown, with a warning: FFmpeg is there, so this is a real error); it is tried again at the next start |
| Write | `WriteMovieFile`: picture times from the PSMF display PTS (exact on the 3003-tick grid), the sound offset from the first audio PTS ([Sound start](#sound-start)) |

Measured on this Mac with Homebrew FFmpeg 9.0.1 on the player's PSP EU v1.03 copy (scratch only,
nothing kept): `pmr_import import` of the PC folder + the PSP `.7z` converts the movie as part of
the import (whole import 16.7 s; the movie about 0.9 s: pictures 0.5 s, sound 0.3 s); `pmr_import
reconvert` after removing the movie and marking it pending converts it again, byte-identical.

| Check | Result |
| --- | --- |
| Pictures | 1,967, 480 × 272, 21,694,343 bytes of JPEG; file 33,341,519 bytes |
| Our JPEG decode vs FFmpeg's decode of the same Motion JPEG | max \|difference\| **1**, 1.3 % of samples differ (IDCT rounding); PSNR Y 66.5 dB, U 68.3, V 68.7 |
| Our decode vs FFmpeg's H.264 decode of the source | PSNR Y **46.10** dB (FFmpeg's own JPEG decode: 46.11), U 47.7, V 48.4; worst picture 42.9 dB |
| Sound | 2,899,968 sample frames (= 1,416 × 2048) = 65.76 s, **identical** to FFmpeg's direct decode of the `.at3` |
| Speed | our decoder: about 2,300 pictures per second (Release, Apple M5), 77 × real time |

## The converted movie file

`content/movie/<Name>.pmrmovie` (`movie/MovieFile.h`); the game's `InitMovie("Intro", ...)` finds it
by name without regard to case (`OpenInstalledMovie`, `InstalledMovieOpener`). All integers
little-endian.

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 8 | magic `PMRMOVIE` |
| 8 | 4 | format version (1; another version is refused: "import the PSP copy again") |
| 12 | 4 | header size (96) |
| 16 / 20 | 4 / 4 | width / height in pixels |
| 24 / 26 | 2 / 2 | sample aspect ratio |
| 28 / 32 | 4 / 4 | nominal picture rate (30000 / 1001) |
| 36 | 4 | picture count |
| 40 | 1 | picture codec: 1 = baseline JPEG, one picture per index entry |
| 41 | 1 | 1 = full range Y'CbCr (BT.601), 0 = limited |
| 42 | 1 | sound codec: 0 = none, 1 = 16-bit signed PCM, interleaved |
| 43 | 1 | sound channels |
| 44 | 4 | sound sample rate |
| 48 | 8 | sound offset in microseconds (signed): when the first sample plays relative to the first picture; the PSP intro: **−54,789** (the sound starts first) |
| 56 | 8 | sound length in sample frames |
| 64 | 8 | offset of the picture index |
| 72 / 80 | 8 / 8 | offset / size in bytes of the sound data |
| 88 | 8 | reserved (0) |
| index | 24 per picture | offset (8) and size (4) of the JPEG data, reserved (4), display time in microseconds from the first picture (8, signed, not decreasing) |
| then | | the JPEG pictures back to back, then the sound |

`MovieFileDecoder` keeps the file open and reads one picture and one piece of sound at a time;
4:2:2, 4:4:4 and grey pictures are reduced to the 4:2:0 the player takes (`VideoFrame`).

## Sound start

The first ATRAC3plus frame's PTS is 85,069, the first picture's 90,000: the sound starts 4,931
ticks = **54.8 ms = 2,416 samples** before the picture. What FFmpeg does with the start (C, FFmpeg
9.0.1): its ATRAC3plus decoder neither adds nor removes samples: `initial_padding` is 0, no skip
is signalled, and the output is exactly 1,416 × 2048 samples, so sample 0 of the PCM is the first
frame's first output sample, which belongs to that frame's PTS. The converter therefore writes the
PSMF offset unchanged (−54,789 µs). If a build ever returns fewer samples (a decoder delay trimmed
at the start), the converter starts the sound that much later.

Why the lead-in is there (I): 2,416 samples ≈ 2048 + 368, the ATRAC3plus decoder delay that
PSP-side players skip in `.at3` files (one frame plus the filter bank's delay). The movie's muxer
evidently started the sound one decoder delay early so that the decoded content lines up with the
first picture; FFmpeg's decoder (the same algorithm) has the same delay, so playing its output
from the PTS keeps the original's sync. The movie's first 6,769 samples (0.15 s) are digital
silence, so the start cannot be checked by ear; the figure above is checked by sample counts.

## Our JPEG decoder

`movie/Jpeg.h`: own code from ITU-T T.81 (no third-party code). Reads SOF0 / SOF1 (sequential,
Huffman, 8-bit), 1 or 3 components with sampling factors 1 or 2 (4:2:0, 4:2:2, 4:4:4, 4:4:0, grey),
interleaved and single-component scans, DQT with 8 or 16-bit entries, DHT (canonical codes; 9-bit
lookup table plus a by-length path for longer codes), DRI / RSTn, byte stuffing; skips APPn and
COM. Refuses progressive, lossless, hierarchical, arithmetic-coded and 12-bit JPEG and DNL with a
message. Inverse DCT: separable, 13-bit integer basis (`round(C(u)/2 cos((2x+1)uπ/16) · 2^13)`),
rows then columns with 3 extra bits between, clamped so damaged data cannot overflow. Damaged data
(read past the end, bad codes, missing restart markers) fails the picture, it never reads outside
the buffer (400 randomly damaged streams under ASan / UBSan in the tests).

## What is implemented

| File | What |
| --- | --- |
| `movie/Psmf.h` | PSMF header, MPEG-1 / MPEG-2 program stream reader, PES timestamps, H.264 RBSP + SPS parser (size, cropping, POC type, VUI range and timing), access-unit splitter, `DemuxPsmf` (video units with PTS / DTS and interpolated display times; ATRAC3plus frames, parameters and times), `MakeAtrac3PlusWav` (RIFF `WAVE_FORMAT_EXTENSIBLE`, ATRAC3plus sub-format GUID, block align = frame) |
| `movie/MoviePlayer.h` | `IMovieDecoder` (pictures in display order + PCM), `IMovieOutput`, `MoviePlayer` (audio clock with lead-in offset, wall clock after the last sample or without sound, late pictures dropped, pause, end when pictures and sound are done), `EnhancedFMVideo` (PSP FMVideo interface; a missing movie behaves like the PC base), `FitPicture` (letterbox, SAR), `RunMovieSkip` (any button, edge-triggered with `game/IntroSkip`) |
| `movie/Jpeg.h` | our baseline JPEG decoder ([above](#our-jpeg-decoder)), `ReadJpegHeader`, `SplitJpegStream` (Motion JPEG → pictures) |
| `movie/MovieFile.h` | the `.pmrmovie` writer and reader, `MovieFileDecoder : IMovieDecoder`, `OpenInstalledMovie` / `InstalledMovieOpener` (the `MovieOpener` for `EnhancedFMVideo`) |
| `movie/Yuv.h` | Y'CbCr 4:2:0 → RGBA, BT.601 full / limited range (for the GL path) |
| `movie/sdl3/MovieOutputSDL3.h` | IYUV streaming texture with the movie's colour space (`SDL_COLORSPACE_JPEG` / `BT601_LIMITED`), `SDL_AudioStream` on the default playback device, `PlayMovieSDL3` (blocking loop, any key / mouse / gamepad button skips) |
| `import/MovieConvert.h` | finding the player's FFmpeg, `ConvertPmfToMovieFile`, the importer's `IntroMovie` converter and readiness check |
| `import/Process.h` | `RunProcess`: runs a program without a shell, output to a log file, polled cancel (POSIX `posix_spawn`; Windows `CreateProcessW`, no console window) |
| `import/Importer.h` | converter slots with a readiness check (`ConverterReadyFn`, `ConverterReady`, `WaitsForMissingProgram`), progress and cancel for conversions (`ConvertJob::observer` / `cancel`) |
| `setup/SetupScreen.cpp` | items waiting for a missing program are not shown (`Hidden`) |
| `movie/cli/pmr_movie.cpp` | `info`, `demux`, `convert <Intro.pmf> <out.pmrmovie> [--ffmpeg <path>]`, `check <file.pmrmovie>`, `frames <file.pmrmovie> <out.yuv> [<out.pcm>]` |
| `import/cli/pmr_import.cpp` | `reconvert <user-data-dir>`: what the game does at start |
| `tests/test_movie.cpp` | 289 checks: the demuxer, player, FMVideo and skip checks, plus the JPEG decoder on hand-made streams (`tests/jpeg_fixtures.h`: chosen coefficients written with our own Huffman coder, compared with a double-precision reference IDCT within ±1: 4:2:0 odd size, 4:2:2 with restart markers, 4:4:4 with 16-bit tables, grey, single-component scans, SOF1, byte stuffing, long codes), the refusals (progressive, arithmetic, 12-bit, no tables, cut data, random damage), `SplitJpegStream`, the movie file (round trip, file = memory form, lookup by name, playback through `MoviePlayer` and `EnhancedFMVideo`, 4:2:2 / grey reduced to 4:2:0, damaged headers and pictures) |
| `tests/test_movie_convert.cpp` | 79 checks with a stand-in FFmpeg (process runner replaced): the candidate list, finding and probing (not FFmpeg, no ATRAC3plus decoder, uninstalled later), the whole conversion of a synthetic PSMF (arguments, progress, times, sound offset, the `yuv420p` retry, trimmed sound, FFmpeg errors, wrong picture count, short sound, damaged input, cancel), the importer slot (silently pending without FFmpeg, converted later, failure reported and retried, cancel keeps it pending), `RunProcess` on POSIX (exit code, output, arguments without a shell, cancel) |
| `tests/test_movie_sdl3.cpp` | 28 checks with the dummy video / audio drivers and the software renderer |

The import and setup tests make the movie converter "not ready" (`SetConverterReady`), so they never
run the developer's own FFmpeg.
