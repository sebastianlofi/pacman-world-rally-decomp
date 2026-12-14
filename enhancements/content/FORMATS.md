# Content importer: file formats

Structure of the files the content importer reads (the player's own disc images and packs) and
writes (PC packs). **No game data is in this file or this repository**: only layouts, field
meanings and where they come from. Code: `content/*.h` (library `pmr_enh_content`), command-line
front end `content/cli/pmr_content.cpp`, tests `tests/test_content.cpp` (synthetic data only).
The design the formats serve is [README.md](README.md) (Part B).

Evidence: **C** = read from code (decomp `src/`, PSP symbols `PMR_PSPwSYM.prx`) or checked on
data; **I** = inferred. Addresses: PC `0x00xxxxxx`, PSP `0x000xxxxx` (PSP EU v1.03), GameCube
`0x80xxxxxx`.

## Contents

- [Disc images and archives](#disc-images-and-archives)
- [Pack container](#pack-container)
- [Entry (data pack)](#entry-data-pack)
- [Textures](#textures)
- [Sound block](#sound-block)
- [Inside the data section: course packs PSP vs PC](#inside-the-data-section-course-packs-psp-vs-pc)
- [Models](#models)
- [Kart pack and the CPU roster](#kart-pack-and-the-cpu-roster)
- [Validation on real data](#validation-on-real-data)

## Disc images and archives

| Container | Layout | Reader |
| --- | --- | --- |
| ISO 9660 (PSP UMD, PS2 DVD) | 2048-byte sectors; primary volume descriptor at sector 16 (`CD001`, type 1), root directory record at PVD +156; directory records `{u8 len, u8 ext, u32le lba, u32be, u32le size, u32be, date[7], u8 flags (2 = dir), ..., u8 nameLen @32, name @33}`; names end in `;1`. A PSP disc has `UMD_DATA.BIN` (`ULES-00705\|...`) and `PSP_GAME/`; a PS2 disc has `SYSTEM.CNF` (`BOOT2 = cdrom0:\SLUS_213.28;1`) | `ReadIso9660` |
| CSO v1 (PSP, `.cso`) | magic `CISO`, u32 header size (0x18), u64 image size, u32 block size (0x800), u8 version, u8 index shift; then `blocks + 1` u32 index entries: `(entry & 0x7FFFFFFF) << shift` = block start, bit 31 = stored uncompressed; other blocks are raw DEFLATE (RFC 1951, no zlib header). v2 (LZ4) / ZSO are reported as unsupported | `CsoSource`, `InflateRaw` |
| GameCube disc (`.iso`, `.gcm`) | magic 0xC2339F3D at 0x1C, game id at 0 (`G89EAF`); FST offset / size at 0x424 / 0x428 (big-endian, not shifted); FST entries 12 bytes `{u8 dir, u24 name offset, u32 offset (dir: parent), u32 size (dir: next index)}`, entry 0 = root with the entry count, string table after the entries | `ReadGameCubeFst` |
| GameCube CISO (`.ciso`) | magic `CISO`, u32le block size (0x200000), 0x7FF8-byte map (1 = block stored), data from 0x8000 in map order; absent blocks read as zeros. Told apart from a PSP CSO by the word at +4 (CSO: 0x18 or 0) and the block size at +0x10 | `GcCisoSource` |
| 7z (`.7z` holding an image) | signature header (32 bytes: `7z\xBC\xAF\x27\x1C`, version, next-header offset / size / CRC); header plain (0x01) or LZMA-encoded (0x17); pack info, folders (coders), sub-streams, file names (UTF-16LE). Supported coders: LZMA (`03 01 01`, 5 property bytes), LZMA2 (`21`, 1 byte), Copy (`00`); one coder per folder. The image member is decoded as a stream (`StreamSource`): the first 8 MB stay cached for the file system, files are read in disc order (`Disc::ExtractInOrder`), a backwards read restarts the stream | `SevenZipArchive`, `LzmaReader`, `Lzma2Reader` |

`OpenDisc(path)` detects all of these and returns the kind (PSP / PS2 / GameCube), the game id and
the file list.

For the setup screen's sources (`import/Sources.cpp` uses them):

| Container | Layout | Reader |
| --- | --- | --- |
| Raw CD (`.bin` / `.img`, the PC disc) | 2352-byte sectors: sync `00 FF×10 00`, 3-byte address, mode byte at +15; user data at +16 (Mode 1) or +24 (Mode 2 Form 1), 2048 bytes, then EDC / ECC. A `.cue` sheet names the file of the first `MODE1/2352` / `MODE2/2352` track | `UnwrapRawCd`, `RawCdSource`, `CueDataTrackFile` (`CdImage.h`) |
| Zip (`.zip`, a copied game folder or an image) | end-of-central-directory record `PK\5\6` in the last 64 KB (Zip64 locator `PK\6\7` / record `PK\6\6` when fields are 0xFFFF / 0xFFFFFFFF); central entries `PK\1\2` (method, CRC, sizes, local header offset; Zip64 extra field id 1); local header `PK\3\4` (30 bytes + name + extra). Methods: stored (0), deflate (8, raw DEFLATE, CRC-checked); encrypted members refused | `ZipArchive` (`Zip.h`) |
| 7z with loose files (a copied game folder) | as above; `SevenZipArchive::OpenFolder` decodes a solid block once for all wanted members in `offsetInFolder` order | `SevenZipArchive::OpenFolder` |
| SHA-256 | FIPS 180-4; the known retail files' sizes and hashes are in `import/KnownReleasesData.inc` | `Sha256` (`Sha256.h`) |

## Pack container

All versions use one container (`.xpc` PC, `.xpp` PSP, `.xgc` GameCube, `.xps` PS2, `.xdx` Xbox
prototype) (C: PSP `DataPack_Base::LoadFile` 0x00116518 = PC 0x004A3FB0, `src/PMR/agents/r6_gs.cpp`):

```
0x00  u32 0x020100A0, u32 0x040100AF   magic (big-endian on the GameCube, else little-endian)
0x08  u32 version                      0x10B (PC, PS2, GC, Xbox), 0x112 (PSP)
0x0C  u32 n                            entries
0x10  n x {u32 type, u32 group, u32 id, u32 c, u32 size, u32 offset}
      entry header at 0x10 + 24 * n + offset; size = bytes of the entry (header .. relocations)
...   entries back to back, in directory order (PC / PSP / GC: no gaps)
end   0x80 bytes of spaces (every PC, PSP and GC pack)
```

- `type` = the entry version (0x10B / 0x112). The loader looks an entry up by `(group, id)`: course
  packs have group 3 (a small part shared by the modes) and group 4 (the level); the kart pack has
  group 8 (shared kart data), group 0 ids 1–16 (player karts) and 101–116 (their AI versions).
- `size` is also the **sort key** of `DataPack_Base::GetDataPackIDs` (PSP 0x00116A8C, PC 0x004A44D0;
  item +0x10), see [the CPU roster](#kart-pack-and-the-cpu-roster).
- PS2: every entry header starts on a 0x800-byte boundary and the blocks inside an entry are
  sector-aligned too (data starts at the next 0x800 boundary after the tables; the sound block layout
  differs). `PackFile` keeps PS2 entries as opaque bytes (header words parsed); nothing in the
  importer needs PS2 pack contents.

## Entry (data pack)

(C: PSP `DataPack_Base::LoadDataPack` 0x00115CE8 = PC `0x004A3AC0`, `src/PMR/agents/w3_gs.cpp`;
`ReloadSoundFromDataPack` 0x004A3400.) Header: 0x1E u32 words (0x78 bytes); **PSP 0x20 words
(0x80 bytes)**: two extra words at 0x50 before the pack slots.

| Word | Offset | Meaning |
| --- | --- | --- |
| 0 | 0x00 | data section size |
| 1 | 0x04 | sound data size (0 = no sound block) |
| 2 | 0x08 | sound relocation count |
| 3 | 0x0C | relocation count |
| 4 | 0x10 | texture fixups (8 bytes each) |
| 5 | 0x14 | texture count |
| 6 | 0x18 | texture descriptor table, data offset |
| 7 | 0x1C | sound-handle fixups (8 bytes each) |
| 8 | 0x20 | sound descriptor count |
| 9 | 0x24 | sound descriptors, offset in the sound data |
| 10 | 0x28 | copied to GamePack +0x14 |
| 11 | 0x2C | data offset, GamePack +0x4C |
| 12 | 0x30 | shader resource count (`m_res`, 12 bytes each) |
| 13 | 0x34 | shader links {key, res index} (8 bytes each) |
| 14 | 0x38 | pointer fixups (8 bytes each) |
| 15 | 0x3C | shader resource table, data offset |
| 16, 17 | 0x40, 0x44 | GamePack +0x54; data offset GamePack +0x58 |
| 18, 19 | 0x48, 0x4C | sound bank A / B offsets in the sound data |
| PSP 20, 21 | 0x50, 0x54 | localised-string table: count, data offset (8-byte `{key*, value*}` records, `DataPack_Base::Localize` 0x00116E38) |
| 20–29 (PSP 22–31) | | two `PackSlot`s (other packs this one references, e.g. the name `gShared`), filled at run time |

Layout after the header (all sizes from the header; `pad32(x)` = bytes to the next multiple of 32):

```
sound block (if word 1 != 0):  word 2 x u32 relocations (offsets in the sound data), pad32, sound data
texture fixups:   word 4  x {u32 data offset, u32 ref}    slot = handle of texture `ref`
shader links:     word 13 x {u32 key, u32 res index}
handle fixups:    word 7  x {u32 data offset, u32 ref}    slot = sound handle `ref`
pad32 of the three tables together
data section:     word 0 bytes                            all engine structures
pointer fixups:   word 14 x {u32 data offset, u32 ref}    ref 0: slot += data base (a relocation);
                                                          ref high 16 bits = other pack's id: slot =
                                                          that pack's data word [ref & 0xFFFF]
relocations:      word 3  x u32 data offset               slot += data base
```

`ref` of a texture / handle fixup: low 16 bits = index; high 16 bits = another pack's id (0 = this
pack). Pointers inside the data section are data-relative offsets; the loader adds the in-memory
base. The data section starts with the pack's root object (a course pack: the level header with
the collision grid at +0xA0; GetScript-style packs: `{u32 count, ptr}` to `{object*, key}` pairs).

`PackFile::Parse` keeps every byte (pads, trailer), so `Write` reproduces the file exactly;
`Write` recomputes counts, sizes and directory offsets from the vectors when they change.

## Textures

Descriptor table: header word 5 entries of 0x40 bytes at data offset word 6
(`Gfx::TexHeader`): `{u8 format, u8 mips, u8 log2 width, u8 log2 height, u32 a, u32 b,
char name[0x34]}` (byte order of the pack).

| Version | `a` | `b` | Relocated word |
| --- | --- | --- | --- |
| PC, Xbox, PS2 | 0 | pixel data, data offset | +8 (C: every PC descriptor's +8 is in the relocation list, none of +4) |
| GameCube | alpha plane (0 = none) | colour plane | +8 (and +4 when an alpha plane exists) |
| PSP | `{u32 CLUT*, u32 pixels*}` record, data offset | 0 | +4 (every PSP descriptor) |

| Version | Format byte | Pixels |
| --- | --- | --- |
| PC | 0xA0 (also 0x20 / 0x90) | RGBA8, rows top-down; `mips` extra levels follow (C: `GLTextureSet::Upload` 0x004C0200) |
| PC | 0x18 | RGB8 |
| PC | bit 0x40 set: 0x41 (also 0xC3) / 0xC5 | DXT1 / DXT5, linear 4x4 blocks; only the base level is used (the PC builds mips with `gluBuild2DMipmaps`) |
| PSP | 0x44 / 0xC4 | T4: 16-entry CLUT RGBA8888, 4-bit indices, low nibble first |
| PSP | 0x48 / 0xC8 | T8: 256-entry CLUT RGBA8888 |
| PSP | 0x0F / 0x10, 0x18 | GE 5551 / GE 8888 (supported by `TextureManager_PSP::_SetTexture` 0x000EB964; not used by any retail pack) |
| GameCube | 0x41 | GX CMPR colour plane (8x8 tiles of four DXT1-like 4x4 blocks, big-endian) |
| GameCube | 0xC1 | CMPR colour plane + CMPR plane whose green level is the alpha |
| GameCube | 0xC2 | not decoded (40 textures on the disc; not needed) |
| PS2 | see `input/GLYPHS.md` | not needed by the importer |

PSP textures are always **swizzled** (`TexMode(..., swizzle 1)`): 16-byte x 8-row blocks, row
stride at least 16 bytes (T4: 32 pixels, T8: 16, 5551: 8, 8888: 4), height padded to 8 rows.
High bit 0x80 of the PSP / PC format byte: the texture has alpha (I).

PC formats seen on the disc: 0x41 2,766, 0xC5 2,568, 0xA0 535, 0x18 11; PSP: 0xC8 809, 0x48 666,
0x44 140, 0xC4 99 (all packs of each version, C).

**PSP -> PC (implemented, `ConvertPackTexturesToPc`):** a PSP texture becomes PC 0xA0 RGBA8
appended to the data section (32-byte aligned), descriptor `a = 0`, `b` = the new offset, and the
relocation of descriptor +4 moves to +8. With a `TextureLibrary` of the player's PC packs, a
texture whose name exists there takes the PC data (format, mips, resolution) instead.

## Sound block

Sound descriptors (0x20 bytes, header word 8 of them at word 9 in the sound data; their first
word is in the sound relocation list): `{u32 samples*, u32 size, u32 loop (-1 = none), u32 rate,
u32 0, u16 volume 0x7FFF, u16 0x0010, u32 0, u32 0}`. Same layout and values on PC, PSP and GC
(C, course packs). The samples:

| Version | Samples |
| --- | --- |
| PC | 16-bit PCM, little-endian, mono, at `rate` (22050 Hz in the courses) |
| GameCube | the same PCM, big-endian (byte-identical sample values: correlation 1.000 for all 116 CG sounds) |
| PSP | PlayStation ADPCM ("VAG" frames without a file header): 16-byte frames `{u8 predictor << 4 \| shift, u8 flags (bit 0 = end), 14 bytes = 28 4-bit samples, low nibble first}`, filters {0,0}, {60,0}, {115,-52}, {98,-55}, {122,-60} / 64. Each sound starts with one silent frame (28 samples) |

Decoded PSP sounds against the PC PCM of the same course: same count (116 in CG), same rates,
mean correlation 0.948, 104 of 116 above 0.9 (lag 28 for the leading frame) (C, `snd-compare`).
The PSP stores about 3.5x less (ADPCM); the PC sounds are the better source wherever the PC pack
has the course. Only SS (no PC pack) needs ADPCM -> PCM (`DecodePsAdpcm`).

## Inside the data section: course packs PSP vs PC

Ground truth: the 15 courses that exist as PC `*_l1.xpc` and PSP `*_L1.xpp` (the PSP ones read
from the player's UMD image). Method (scripts in the decomp repository, `build/e4/`): walk both
data sections' relocated pointer graphs in parallel from the root, pair objects, compare the
non-pointer bytes; plus dedicated comparisons of models, collision, textures and sounds.

| Part | PC | PSP | Difference / conversion |
| --- | --- | --- | --- |
| Container, entries | 0x10B, 0x78 header | 0x112, 0x80 header (localisation words) | drop words 20 / 21, version 0x10B |
| Level header, collision grid header (data +0, +0xA0) | | | same layout; offsets inside differ |
| **Collision** (uniform grid of cells, each with BSP trees of 32-byte nodes `{normal[3], d, surface, u16 front, u16 back, pad}`; README of the extraction work) | | | **same format**. Byte-identical nodes in 9 of 15 courses (CG FH JS KK MM RH SC TF WW; SC / CC / FT / LL / PC have a few edited cells; GM and RM were rebuilt on the PSP). The tree header's third word differs (run-time / tool value, not data). **Copy as is** |
| Placements, level scripts, paths, volumes, motion tracks, shader defs | | | Pointer-graph pairing: 79–93 % of paired objects identical (e.g. CG 17,811 of 19,606, TF 22,159 of 23,973, GM 8,758 of 11,117); the rest differ in size or bytes where the model set differs. Same structures: the converter keeps them in place (it only appends to the data section) |
| **Model record** (`.gx`: `{u16 version, u16 LOD count, lists*, name*, LOD distances*, bounds}`, [Models](#models)) | version **0x0601** (`ShapeVersion` 0x004B4980 -> 0x601) | version **0x0602** (`ShaderManager_PSP::ShapeVersion` 0x000EA2D8) | record layout the same; the mesh behind it differs |
| Model set | e.g. CG 275 models / 621 meshes | CG 254 / 553 | identical name sets in FH, KK, MM, TF; the other 11 courses have the scenery split differently on the PSP (PC names such as `cloudGardenCG_105` are absent) |
| **Mesh** (material block M, 0x38 bytes, then the shape) | M+0x38 vertex count, +0x3C attribute mask (1 pos, 2 normal, 4 colour, 8 uv), +0x44 positions (float3), +0x48 colours (RGBA8), +0x4C normals (float3), +0x50 UVs (float2), +0x58 draw count, +0x5C draws `{u32 triangles, u32 first vertex, ...}` 16 bytes each, drawn with `glDrawArrays(GL_TRIANGLES)` (C: 0x004C0830, 0x004C0900): **unindexed triangle lists, separate float arrays** | M+0x38 vertex count, +0x3C batch count, +0x44 **GE vertex type** (seen 0x11A, 0x122, 0x120, 0x180, 0x118, 0x3A2: 16-bit or float positions, 16-bit UVs, 4444 colours, 8-bit normals, skinning weights), +0x4C.. per-shape floats (dequantisation / bounds, I), +0x64 batch `{u32 bones, u16 bone[8], u32 count @0x14, u32 extra vtype bits @0x18, u32 primitive @0x1C (3 triangles, 4 strip), vertices* @0x20}`, drawn with `sceGuDrawArray(prim, vtype, count, 0, vertices)` (C: `ShaderManager_PSP::RenderGeometry` 0x000E85D4): **interleaved quantised GE vertices, mostly strips** | **done** ([Models](#models)): GE vertices decoded, strips unstripped, PC float arrays + draw records written in place of the PSP shape |
| Shader links / `m_res` | | | same structures |
| Textures | DXT / RGBA, often larger (in CG 108 of 230 shared names larger on PC) | CLUT, swizzled | done (`ConvertPackTexturesToPc`); prefer the PC texture by name |
| Sounds | PCM16 | ADPCM | done: decoded (`DecodePsAdpcm`), leading silent frame dropped; the PC sound with the same samples preferred |
| Localised strings | text | key pointers + table (header words 20 / 21) | done: resolved with `LOC/PMR.eng` at conversion |

**PSP L2 (Clockbuster) vs PSP L1, all 16 courses (C):** the L2 pack is the L1 pack minus about
110 models (critters, hazard rigs, letters) plus `stopwatch_GREEN` / `stopwatch_RED`; **collision
cells byte-identical** in every course compared (15 of 16; KK not compared); fewer textures
(e.g. 235 -> 161). The converter converts the L2 pack whole and takes PC meshes / textures /
sounds by name from the PC packs (the course's own L1 first).

## Models

(C: PC `ShaderManager_GL::_SetArrays` 0x004C0830, `_DrawPrim` 0x004C0900, `_Draw_Skin` 0x004C11D0,
`ShaderManager::_DrawEntry` 0x004C4400; PSP `ShaderManager_PSP::RenderGeometry` 0x000E85D4; checked on
all 15 courses with the oracle. Code: `content/convert/Models.h`, `GeVertex.h`.)

**Record** (both versions): `{u16 version (0x601 PC / 0x602 PSP), u16 LOD count, u32 lists*,
u32 name* ("....gx"), u32 LOD distances* (floats, 1e8 for the last), bounds (centre, radius, min,
max)}`; `lists` holds one `{u32 mesh count, mesh**}` per LOD (63 models per course have 3 LODs,
a few 2). A mesh pointer may be 0. **The meshes of a model are not in the same order on the two
versions**: they pair by the material block (with the texture slot compared by texture name).

**Material block M** (0x38 bytes, both versions; [the shader note](#inside-the-data-section-course-packs-psp-vs-pc)):
M+0x00 type (0 normal, **1 skinned on the PC** (the PSP has 0: it skins in hardware), 2 shadow
volume), M+0x18 ShaderTarget (render flags, UV scroll, M+0x28 texture slot = a texture-fixup target;
the PC tool left `0xCCCC` in its high half), M+0x2C colour. Byte-identical between the versions
except the texture slot's high half and the skinned type.

**PC shape** (M+0x38..0x5F, arrays after it):

| Offset | Field |
| --- | --- |
| +0x38 | vertex count (3 per triangle) |
| +0x3C | attribute mask: 1 positions, 2 normals, 4 colours, 8 UVs, 0x10 skinned |
| +0x40 | 1 = skinned (`_DrawEntry` sends it to `_Draw_Skin`) |
| +0x44 / +0x48 / +0x4C / +0x50 | positions (float3) / colours (RGBA8) / normals (float3) / UVs (float2), 0 = none |
| +0x54 | skinned: one bone index (u8) per vertex, an index into the pose's bone matrices (CPU skinning into 10,000-vertex buffers) |
| +0x58 / +0x5C | draw count / draws `{u32 triangles, u32 first vertex, u32 bone count, u16* bones}` (bones: skinned only, the list padded to twice the count) |

Shadow meshes (type 2): a closed shadow-volume triangle list with a face normal per vertex
(positions + normals), extruded by the vertex program (`_DrawShadowVolume`).

**PSP shape**: M+0x38 the PC vertex count (kept from the source art: equal to the PC mesh's in
every pair; 0 on shadows), +0x3C batch count, +0x40 attribute flags (0x10 16-bit positions, 0x08
weights, 0x02 normals, 0x20 UVs, 0x40 colours; I), +0x44 GE vertex type, +0x48 0x40000, +0x4C position
scale (float3: the largest |coordinate| per axis), +0x58 UV scale (float2), +0x64 batches of 0x24
bytes `{u32 bone count, u16 bone[8], u32 vertex count @0x14 (low 16 bits), u32 extra type bits
@0x18 (0xC000 = 4 weights), u32 primitive @0x1C (3 triangles, 4 strip), vertices* @0x20}`; bones
are indices into the same pose matrices as the PC's. Empty meshes: type 0, no batches. Shadows:
type 0x180, no batches, edge / end-cap data behind M+0x64..0x7C (`ShapeShadowEdgeData_PSP`; I, not decoded: the converter takes the PC shadow mesh by name, else leaves the shadow out).

**GE vertices** (types seen 0x11A, 0x122, 0x120, 0x118, 0x3A2, 0x3A0, 0x180): weights, UVs,
colour, normal, position, each aligned to its element size, the vertex to the largest. Decoding:
- positions 16-bit: the game's tool **truncated** `x / scale * 32767`; `(q ± 0.5) / 32767 * scale`
  gives the source within half a step (the GE draws `q / 32768 * scale`, up to two steps off);
  float positions (skinned meshes) as they are;
- UVs 16-bit unsigned `/ 32768 * uvscale`. Being unsigned, about a third of the triangles were
  moved by whole texture repeats against the PC's UVs (same picture with wrapping);
- colours ABGR4444 (R in the low nibble) → RGBA8 (`n * 17`); normals 8-bit, normalised;
- weights 8-bit `/ 128`; the PC's single bone is the one with the largest weight (equal to the PC
  bone in every pair).

Strips: triangle `i` is `(i, i+1, i+2)`, odd ones `(i+1, i, i+2)`; triangles with two equal encoded
positions are the joins between strips and are dropped. The result has the PC's winding.

**Conversion in place** (`ConvertModelsToPc`): the record's version becomes 0x601; each mesh's
M+0x38..0x5F is overwritten with the PC header (relocations there removed, new ones added) and its
arrays are appended to the data section; the PSP vertex data stays behind unused. Records,
material blocks, texture fixups, shader links and every other object keep their offsets.
## Kart pack and the CPU roster

Kart pack (`Kart.*`): group 8 id 2 (shared), group 0 ids 1–16 (player karts) and 101–116 (the AI
versions); every version has all 32, Mappy (16 / 116) and Mr. Driller (14 / 114) included (C).
The CPU karts are chosen in **PSP `State_ProgressionManager::LoadWorldProcess`** (PC 0x0041C9F0,
state 7; PSP 0x0001DE64; `src/PMR/agents/r11_gs.cpp`) from the group-0 ids **sorted by directory
size** (`GetDataPackIDs` sort type 2): humans' karts and characters whose code variable 0x82E
reads 1 (locked) are taken (not in network games), then each CPU slot gets the first free id
above 100. The game data decides only the order; details and per-version fields in
`game/CpuRoster.h`.

## Validation on real data

Run on the player's own copies (PC install; PSP EU v1.03 `.7z`; GameCube USA `.ciso`; PS2 USA
`.iso`), with `pmr_content`:

- `pack-roundtrip`: all 28 PC packs, 10 PSP packs, 5 GameCube packs and 5 PS2 packs written back
  **byte-identical**; with `--fresh` (pads recomputed, written as zeros) all 43 PC / PSP / GC packs
  are still identical (every pad is zero-filled in the retail packs).
- `disc-ls` / `disc-extract`: PSP `.7z` (LZMA, 420 MB image): directory in 0.1 s, 29 course packs
  (315 MB of the image) in 4.4 s, byte-identical to an extraction with libarchive; GameCube CISO and
  PS2 ISO files identical to earlier extractions.
- `tex-convert` + `tex-compare` (PSP L1 converted to PC textures vs the PC L1, by name): 15
  courses, 3,542 textures in both, all decoded; mean absolute difference at the smaller size 1.9–2.3
  (0–255 scale), 98–99 % of textures below 16; the outliers are font sheets with different button
  art. GameCube vs PC (CG): 219 decoded, mean 6.9 (CMPR is lossy).
- `snd-compare`: see [Sound block](#sound-block).
- `course-oracle`: the whole converter on the 15 PSP L1 courses against the PC L1 packs:
  590,547 of 590,720 PC triangles matched, every converted pack passes `pack-check` (as all 28
  retail PC packs do); details in [README.md](README.md#b1-psp-pack--pc-pack-conversion).
  `course-convert`: SS_L1, SS_L2 and the 15 other L2 packs, 0.5–1 s each, all pass `pack-check`.
