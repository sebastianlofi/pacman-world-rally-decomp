# Controller button glyphs: the original art and the generated set

The enhanced build shows **glyphs generated at import time from the player's own data**:
the game's own button shapes with the symbol inside swapped per
controller family (the generator: [GlyphGen.h](GlyphGen.h); the rules: section "Generated glyphs"
below). This file first lists what button art exists in each version of the game, where and in
which format (the generator reads the PC and PSP parts of it), then the generated set and how
the build finds a glyph. **No game data is in this repository** (no images, no texture bytes).

Versions checked (all packs of each disc were scanned by texture name; the packs below were
decoded and every listed glyph was looked at):

| Version | Packs with button art |
| --- | --- |
| PC retail | `Intrface.xpc`, prompt fonts in `gShared.xpc` and every level pack |
| GameCube USA (`G89EAF`) | `Intrface.xgc`, `Kart.xgc`, prompt fonts in `gShared.xgc`, `*a.xgc`, `*_L1.xgc`, `Award.xgc` |
| PS2 USA (`SLUS-21328`) | `PMR/INTRFACE.XPS`, `PMR/KART.XPS`, prompt fonts in `PMR/GSHARED.XPS`, `PMR/*A.XPS`, `PMR/L1/*.XPS`, `PMR/AWARD.XPS` |
| PSP Europe v1.03 | `PSP_GAME/USRDIR/Kart.xpp`, prompt fonts in `gShared.xpp` and the level packs |
| Xbox prototype, 18 Feb 2006 | `Intrface.xdx` |

## Summary: which button sets exist

| Button set | Where | Covers |
| --- | --- | --- |
| **GameCube** | GameCube disc only | **A, B, X, Y, R** (button textures); A / B also as the prompt-font cells |
| **PlayStation 2** | PS2 disc; three of them also in every PC install | **Cross, Circle, Square, Triangle, R1** (PC: Cross, Square, R1) |
| **PSP** (PlayStation shapes, white on black) | PSP UMD | Cross, Circle, Triangle |
| **PS2 atlas** (prototype only) | Xbox prototype disc | Square, Triangle, Circle, Cross, R1, **L1, Select, Start, D-pad, analog stick** |
| **Keyboard** | PC | Enter and Esc key caps (prompt fonts) |
| Whole-pad pictures | GC / PS2 / PSP discs, Xbox prototype | `Int_hud_GC_Controller`, `Int_hud_PS2_Controller`, `Int_hud_PSP_Controller`, `Menu_PS2C_1_256x256` (DualShock 2) |

**Not in any version:** Xbox-style A / B / X / Y (green / red / blue / yellow; the Xbox build was
cancelled and the February 2006 prototype only carries PS2 art), LB / RB / LT / RT, L2 / R2, the
GameCube L, Z and Start buttons, Switch ZL / ZR / + / -, Start / Options / Menu / View in retail
data, sticks and D-pad in retail data (only inside the whole-pad pictures). The enhanced build
generates all of these from the PC shapes (section "Generated glyphs").

## Prompt fonts: the `{` and `}` cells

Prompt text uses two placeholder characters: `{` = confirm (Interface Accept), `}` = back
(Interface Back), e.g. "Press { to Return to Main Menu". The prompt fonts are 32x32-cell sheets
whose charset (style 1 of the font manager's per-language tables; English at PC 0x00501B44) is

    0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?;:+-*/=%"'()@#$^{}

so `{` is cell 56 and `}` cell 57 (`@` `#` `$` are the (R) (C) (TM) marks, `^` is empty). Cell
`n` is at x = 32 * (n % columns), y = 32 * (n / columns), with 8 columns on 256x256 sheets and 16
on the PSP's 512x256 sheets.

| Version | Fonts (`font_32x32_...`) | Size, format | `{` (confirm) | `}` (back) |
| --- | --- | --- | --- | --- |
| PC | `Paccb_PC-nm-nc`, `Paccb_HL_PC-nm-nc`, `Paccb_blue_PC-nm-nc`, `Paccb_green_PC-nm-nc` | 256x256, PC 0xa0 | Enter key cap | Esc key cap |
| GameCube | `Paccb_GC-nm-nc`, `Paccb_HL_GC-nm-nc`, `Paccb_blue_GC-nm-nc`, `Paccb_green_GC-nm-nc` | 256x256, GC 0xc1 | A (teal) | B (red) |
| PS2 | `Paccb_PS2-nm-nc`, `Paccb_HL_PS2-nm-nc`, `Paccb_blue_PS2-nm-nc`, `Paccb_green_PS2-nm-nc` | 256x256, PS2 0xc8 | Cross | **Triangle** |
| PSP | `Paccb_PSP-nm-nc`, `Paccb_HL_PSP-nm-nc`, `Paccb_blue_PSP-nm-nc`, `Paccb_green_PSP-nm-nc` | 512x256, PSP 0xc4 (16 colours) | Cross | Circle |
| Xbox prototype | `Paccb-nm` | 256x256, DXT5 | (charset has no `{}`; cells empty) | |

All four variants of a version carry the same buttons in these two cells (on PC, GameCube and
PS2 identical; on the PSP each variant's 16-colour palette tints them: yellow, gold, white). The
other fonts (`Paccb_grey`, `Paccb_solid1`, `25x25_bw`, `Pac_glow`, `07x08_tiny`, `Time`, `Lap`,
`Speed`, `36x36_pac-font-small`) use other charsets and have no button art. In `PMR.exe` only
the English style-1 charset contains `{}`; the French and German ones (tables at 0x00501D50 /
0x00501E94) end in accented capitals and `&#'` instead. The PSP charset adds accented letters
after `{}`.

The back button differs per platform: B on GameCube, **Triangle on PS2**, Circle on PSP, Esc on
PC. The enhanced build does not copy that: the prompt shows whichever button is bound to
Interface Back (input/PromptText.h).

## Button textures

| Glyph | Version: pack, texture | Size | Format |
| --- | --- | --- | --- |
| A | GC: `Intrface.xgc` and `Kart.xgc`, `Menu_control_button_A_GC-nm-nc.btf` | 32x32 | GC 0xc1 |
| B | GC: `Intrface.xgc`, `Menu_control_button_B_GC-nm-nc.btf` | 32x32 | GC 0xc1 |
| X | GC: `Kart.xgc`, `Menu_control_button_X_GC-nm-nc.btf` (kidney shape) | 32x32 | GC 0xc1 |
| Y | GC: `Kart.xgc`, `Menu_control_button_Y_GC-nm-nc.btf` (kidney shape) | 32x32 | GC 0xc1 |
| R | GC: `Intrface.xgc`, `Menu_control_button_R_GC-nm-nc.btf` | 64x32 | GC 0xc1 |
| Cross | PC: `Intrface.xpc`, `Menu_control_button_X_PS2-nm-nc.btf` | 32x32 | PC 0xa0 |
| Cross | PS2: `INTRFACE.XPS` and `KART.XPS`, `Menu_control_button_X_PS2-nm-nc.btf` | 32x32 | PS2 0xc8 |
| Cross | PSP: `Kart.xpp`, `Menu_control_button_X_PSP-nm.btf` | 32x32 | PSP 0xc8 |
| Circle | PS2: `KART.XPS`, `Menu_control_button_cir_PS2-nm-nc.btf` | 32x32 | PS2 0xc8 |
| Circle | PSP: `Kart.xpp`, `Menu_control_button_Cir_PSP-nm.btf` | 32x32 | PSP 0xc8 |
| Square | PC: `Intrface.xpc`, `Menu_control_button_Sq_PS2-nm-nc.btf` | 32x32 | PC 0xa0 |
| Square | PS2: `INTRFACE.XPS`, `Menu_control_button_Sq_PS2-nm-nc.btf` | 32x32 | PS2 0xc8 |
| Triangle | PS2: `KART.XPS`, `Menu_control_button_tri_PS2-nm-nc.btf` | 32x32 | PS2 0xc8 |
| Triangle | PSP: `Kart.xpp`, `Menu_control_button_tri_PSP-nm.btf` | 32x32 | PSP 0xc8 |
| R1 | PC: `Intrface.xpc`, `Menu_control_button_R1_PS2-nm.btf` | 64x32 | PC 0xc5 (DXT5) |
| R1 | PS2: `INTRFACE.XPS`, `Menu_control_button_R1_PS2-nm.btf` | 64x32 | PS2 0xa0 |
| atlas | Xbox prototype: `Intrface.xdx`, `Menu_controller_buttons_PS2.btf` | 128x128 | DXT5 |
| arrow | all: `HW_controller_arrow.btf` (menu pointer, not a button) | 32x32 (PS2 16x16) | |

Regions of the prototype atlas (x, y, w, h): Square (0, 0, 32, 32), Triangle (32, 0, 32, 32),
Circle (0, 32, 32, 32), Cross (32, 32, 32, 32), analog stick with direction arrows
(64, 0, 64, 64), R1 (0, 64, 64, 32), L1 (0, 96, 64, 32), Select (64, 64, 32, 32), Start
(96, 64, 32, 32), D-pad (64, 96, 32, 32).

Whole-pad pictures: `Int_hud_GC_Controller-nm-nc.btf` (GC, 256x256, `Intrface.xgc` and level
packs), `Int_hud_PS2_Controller-nm-nc.btf` (PS2, 256x256), `Int_hud_PSP_Controller-nm-nc.btf`
(PSP, 256x128), `Menu_PS2C_1_256x256-nm.btf` (Xbox prototype, DualShock 2, DXT5).

## Pack and texture formats

All versions use the same pack layout with per-platform byte order and pixel formats.

**Texture directory.** A run of 0x40-byte entries:
`{u8 format, u8 flags, u8 log2 width, u8 log2 height, u32 a, u32 b, char name[0x34]}`, NUL
padded. Byte order and the two words per version:

| Version | Byte order | `a` | `b` |
| --- | --- | --- | --- |
| PC, Xbox | little | 0 | data offset |
| PS2 | little | 0 | data offset |
| GameCube | big | alpha-plane offset (0 if none) | colour-plane offset |
| PSP | little | data offset | 0 |

Offsets are relative to a block base. The block header holds
`{..., u32 texture count, u32 directory offset}` (directory offset counted from the base), so
base = directory position - directory offset. A pack can hold several blocks (level packs have
one per sub-level); each has its own directory and base.

**Pixel formats:**

| Version | Format byte | Layout at base + offset |
| --- | --- | --- |
| PC / Xbox | 0xa0 | 32 bpp, R, G, B, A bytes in memory, rows top-down |
| PC / Xbox | 0x41 / 0xc5 | DXT1 / DXT5 (D3D, little-endian, linear 4x4 blocks), mip levels follow |
| PS2 | 0x?8 (0x08, 0x48, 0xc8) | 0x10-byte header; CLUT 256 x RGBA (CSM1 order: index bits 3 and 4 swapped; alpha 0..0x80, double it); w*h 8-bit indices stored in the PSMCT32 swizzle (the usual PS2 "8-bit as 32-bit" upload layout) |
| PS2 | 0xa0 | 0x10-byte header; linear RGBA, alpha 0..0x80 |
| GameCube | 0x41 | one GX CMPR plane (colour; 1-bit alpha) |
| GameCube | 0xc1 | CMPR colour plane at `b` plus a CMPR plane at `a` whose grey level is the alpha |
| PSP | 0xc4 / 0xc8 | record `{u32 CLUT offset, u32 pixel offset}` (both from the base; the CLUT follows a 0x30-byte record header), CLUT RGBA8888, 4 / 8 bpp indices (4 bpp: low nibble first) in the PSP GE swizzle (16-byte x 8-row blocks) |

GX CMPR: 8x8 tiles of four 4x4 DXT1-like sub-blocks (top-left, top-right, bottom-left,
bottom-right), big-endian RGB565 endpoints and 2-bit indices, most significant first.

Container formats of the discs: GameCube CISO / ISO (FST offset and size at 0x424 / 0x428 of the
disc header); PS2 and PSP ISO9660; Xbox XDVDFS (volume descriptor at sector 32).

## Generated glyphs

Sources (only these three files are read; GameCube / PS2 / Xbox copies are not import sources):

| Source | Textures | Used for |
| --- | --- | --- |
| PC `Intrface.xpc` | `Menu_control_button_X_PS2-nm-nc` (Cross), `_Sq_PS2-nm-nc` (Square), `_R1_PS2-nm` (R1 pill) | round buttons (Cross with its symbol removed), PlayStation Cross / Square, every pill |
| PC `gShared.xpc` | `font_32x32_Paccb_PC-nm-nc` | the letters and digits of every label; cells `{` / `}` (Enter / Esc caps) |
| PSP `Kart.xpp` (optional) | `Menu_control_button_X_PSP-nm`, `_Cir_PSP-nm`, `_tri_PSP-nm` | PlayStation Cross / Circle / Triangle in the PSP style |

The importer stores the PSP's `Kart.xpp` with the other PSP originals (content item
`PspButtonArt`) and runs the generator after every import (`RebuildGlyphs`, or
`pmr_import glyphs <user-data-dir>`). A failure is only a warning: the prompts then use text.

**Symbol swap** (`ExtractShape`): inside an outline band (a sixteenth of the size; 5 px for the
key caps' frame) the body's shading is fitted as a smooth surface (a cubic polynomial per colour
channel, iteratively reweighted so the symbol's pixels drop out); pixels far from it in
brightness or colourfulness are the symbol, grown by a pixel for its outline, and are filled back
in by harmonic interpolation pulled towards the fitted shading. The symbol's main colour, outline
colour and stroke width are kept for drawing the new symbol in the same style. Letters come from
the prompt font: its characters are a colour-gradient body inside a light line and a black
outline (the light line also draws the counters, e.g. the hole of the A), so the generator draws
the body in the wanted colour and the rest as the outline. Characters the font lacks
(``[ ] \ ` < > _ & ~``) are drawn from small outlines of our own in the same style.

| Family key | Who | Face buttons | Others |
| --- | --- | --- | --- |
| `xbox` | Xbox 360 / One / Series, generic pads | the game's dark button, letters A green, B red, X blue, Y yellow | LB RB LT RT pills, View / Menu icons (Back / Start pills on a 360), LS / RS stick clicks, Guide, Share, P1-P4 |
| `ps` | DualShock 3 / 4, DualSense | the game's shapes: Cross / Square (PC), Circle / Triangle in red / green on the PC button; with the PSP image the PSP's Cross / Circle / Triangle and the Square recoloured to match | R1 (the game's own pill), L1 L2 R2, Select / Start / Share / Create / Options / PS / Touchpad / Mute pills, L3 / R3 |
| `switch` | Switch Pro, Joy-Con pair | grey buttons, white letters (by printed label: A east, B south) | L R ZL ZR pills, + / - icons, Home / Capture pills, LS / RS, SL / SR |
| `steam` | Steam Controller, Steam Deck | grey buttons, white letters | LB RB LT RT and L1 R1 L2 R2 pills, View / Menu, Back / Start, Steam, grips and L4 / R4 / L5 / R5, "..." |
| `gc` | GameCube pads | grey buttons, A green, B red, X / Y white | Z, L, R pills, Start |
| `pad` | every family | | D-pad (`pad_Dpad`, `pad_DpadUp` ...: the pressed arm lit), sticks (`pad_LStick`, `pad_LStick_Left` ...: direction arrows) |
| `kb` | keyboard | | one key cap per bindable key (`kb_<DirectInput name>`): the Esc cap with its symbol removed, wider for long names; label in the game's font, arrows as symbols, numpad keys tagged "NUM", left / right modifiers "L" / "R"; `kb_RETURN` / `kb_ESCAPE` are the game's own caps |

Output in `UserDataPath()/glyphs/`: `<family>_<label>.png` (RGBA, straight alpha, 32 px high,
32-96 px wide; about 220 files), `atlas.png` + `atlas.ini` (`[Glyphs] <name> = x, y, w, h`),
`glyphs.ini` (`GeneratorVersion`, sources). The PNGs are written uncompressed (stored deflate),
about 4 MB in all.

## Mapping used by the enhanced build

[Glyphs.h](Glyphs.h): the family comes from the controller (`DetectController`: SDL3's gamepad
type, then vendor / product id; no override), the label from the button (SDL3's
`SDL_GetGamepadButtonLabel` for face buttons, `ButtonLabel` for the others), and
`PadGlyphName(family, variant, binding, mapping, labels)` / `KeyGlyphName(key)` give
`glyphs/<family>_<label>`. A PlayStation shape label always maps to `ps_`. `ResolvePadGlyph` /
`ResolveKeyGlyph` take the generated image when it is loaded, then (Cross / Square / R1 only) the
PC pack texture while `Intrface.xpc` is resident, else the label as text in the game's font.

## Run-time loading

At start-up the SDL3 layer loads `glyphs/atlas.png` and `atlas.ini` ([GlyphAtlas.h](GlyphAtlas.h); one
texture; the single PNGs are for inspection and other tools); a glyph is available when its name is in
the atlas. The glyph-resolve hook (hook set 15, [../game/PromptArt.h](../game/PromptArt.h)) turns `{` /
`}` in the game's text into the bound button: the glyph image, drawn over the frame in the
placeholder's character cell, where the text can show images; otherwise the label as text
([PromptText.h](PromptText.h) `ExpandPrompts`: "Press { to" -> "Press SPACE to"). The prompts shown are
player 1's.
