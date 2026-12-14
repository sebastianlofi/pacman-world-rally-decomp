// Button glyphs: the game's own button art for every controller family and the keyboard, as
// images GENERATED at import time from the player's own data (input/GlyphGen.h), never shipped.
//
//  - The generator takes the game's button art (PC Intrface.xpc Cross / Square / R1, the PSP's
//    Cross / Circle / Triangle when a PSP image was imported, the Enter / Esc key caps of the PC
//    prompt font) and swaps the symbol inside each shape: A / B / X / Y in the family's colours
//    (Xbox green / red / blue / yellow letters; Switch Pro and Steam grey buttons with white
//    letters; PlayStation keeps the game's shapes), shoulders and triggers on the R1 shape, the
//    system buttons, D-pad, sticks and stick clicks, and one key cap per bindable key.
//  - Which glyph a binding shows follows the LABEL printed on the button: SDL3's
//    SDL_GetGamepadButtonLabel for face buttons (our FaceLabelFor table when SDL reports Unknown),
//    ButtonLabel() for the others. The family comes from the controller (ControllerFamily.h,
//    auto-detected, no override).
//  - Names: "glyphs/<family>_<label>" (PadGlyphName, KeyGlyphName), the PNG
//    UserDataPath()/glyphs/<family>_<label>.png and the same name in glyphs/atlas.ini.
//    Family keys: xbox (Xbox and generic pads), ps, switch, gc, steam (Steam Controller and
//    Steam Deck), kb (keyboard); pad_ for the family-independent D-pad and stick directions.
//  - Without generated glyphs (no import yet, generation failed) the PC pack textures Cross /
//    Square / R1 are used while Intrface.xpc is resident, and everything else is the label as text
//    in the game's font (always works).
//
// Inventory of the art in every version and the generator's rules: input/GLYPHS.md.
// Prompts in text use the placeholder characters '{' (confirm) and '}' (back), drawn by the
// prompt fonts (input/PromptText.h). Hook (glyph-resolve, hooks/15-glyph-resolve.patch): in
// Gfx::Text::Print_ 0x004B6C30 / PrintBlt_ 0x004B6760 / GetPrintSize_ 0x004B6A20 the placeholders
// become the label text, or keep their cell and get the generated image drawn there
// (game/PromptArt.h, input/GlyphAtlas.h, gfx/PromptGlyphDraw.h).
#pragma once

#include "input/Bindings.h"
#include "input/ControllerFamily.h"
#include "input/PadButton.h"

#include <string>

namespace pmr { namespace enh {

// Mirror of SDL3's SDL_GamepadButtonLabel (same order), so this file needs no SDL header.
enum class FaceLabel : int
{
    Unknown = 0,
    A, B, X, Y,
    Cross, Circle, Square, Triangle,
};

// Text printed on the button: "A", "Cross", "ZR", "LB", "View"... (positional input).
// For face buttons the SDL3 label should be preferred (LabelText(FaceLabel)); this table is the
// fallback when SDL reports Unknown.
const char* ButtonLabel(ControllerFamily family, ControllerVariant variant, PadButton button);
const char* LabelText(FaceLabel label);   // "A", ..., "Triangle"; null for Unknown

// Our fallback for SDL_GetGamepadButtonLabel: printed face label at a position for a family.
FaceLabel FaceLabelFor(ControllerFamily family, PadButton button);

enum class GlyphSource : int
{
    OriginalArt = 0,   // an image: generated from the player's game data, or a resident PC pack texture
    TextLabel,         // the label drawn with the game's font
};

struct Glyph
{
    GlyphSource source = GlyphSource::TextLabel;
    std::string texture;   // OriginalArt: "glyphs/<name>" (generated) or the PC pack texture name
    std::string label;     // always set: the text to print when there is no image
};

// Where a piece of art comes from.
enum class ArtOrigin : int
{
    PcPack = 0,   // texture name in the PC packs (Gfx::TextureManager lookup while the pack is resident)
    Generated,    // "glyphs/<name>": UserDataPath()/glyphs/<name>.png, written by input/GlyphGen
};

struct ArtCandidate
{
    const char* label;     // printed label it stands for ("Cross", "R1" ...)
    const char* texture;   // PcPack: texture name; Generated: "glyphs/..." (no extension)
    ArtOrigin origin;
};

// ---- generated glyph names --------------------------------------------------------------------
const char* GlyphFamilyKey(ControllerFamily f);   // "xbox", "ps", "switch", "gc", "steam", "kb"
// A label as it appears in a glyph name: letters and digits only ("+" -> "Plus", "-" -> "Minus",
// "..." -> "More", "Right Pad" -> "RightPad").
std::string GlyphFileLabel(const char* label);
// The printed label of a physical button on a pad (`faceLabels`: SDL3's labels of South / East /
// West / North, may be null).
const char* PadButtonLabel(ControllerFamily f, ControllerVariant v, PadButton physical, const FaceLabel* faceLabels);
// The generated glyph of a physical button ("glyphs/xbox_A", "glyphs/ps_Circle",
// "glyphs/switch_ZR", "glyphs/pad_DpadUp"); empty if the button has no label on this pad.
std::string PadButtonGlyphName(ControllerFamily f, ControllerVariant v, PadButton physical, const FaceLabel* faceLabels);
// The generated glyph of a gamepad binding written in Xbox positions: the face mapping is applied
// first (Bindings.h ApplyFaceMapping), axis directions are the stick glyphs ("glyphs/pad_LStick_Left"),
// trigger axes the trigger buttons.
std::string PadGlyphName(ControllerFamily f, ControllerVariant v, const Binding& b, FaceMapping mapping,
                         const FaceLabel* faceLabels);
// The generated key cap of a key (the game's key name or alias): "glyphs/kb_ESCAPE"; empty for
// unknown keys. Aliases map to the DirectInput name ("UPARROW" -> "glyphs/kb_UP").
std::string KeyGlyphName(const char* keyName);
// Text label of a key cap ("ESC", "ENTER", "SHIFT", "8"; the numpad and the left / right modifiers
// carry their own mark, KeyCapTag), used by the generator and as the text fallback.
const char* KeyCapLabel(const char* dikName);
const char* KeyCapTag(const char* dikName);   // "NUM", "L", "R" or ""

// ---- resolution -------------------------------------------------------------------------------
// `hasTexture` reports whether an image is available (generated glyph loaded, or PC pack texture
// resident); may be null (then only text labels are used).
typedef bool (*HasTextureFn)(const char* textureName, void* user);
Glyph ResolvePadGlyph(ControllerFamily f, ControllerVariant v, const Binding& b, FaceMapping mapping,
                      const FaceLabel* faceLabels, HasTextureFn hasTexture, void* user);
Glyph ResolveKeyGlyph(const char* keyName, HasTextureFn hasTexture, void* user);

// By label alone (no family known): the PlayStation shapes and R1 from the PC pack or the
// generated PlayStation set. Returns the number of candidates written (at most `max`).
int OriginalArtCandidates(const char* labelText, ArtCandidate* out, int max);
const ArtCandidate* AllArtCandidates(int* count);
// First candidate's texture for a label, or null if the label has no art by label alone.
const char* OriginalArtTexture(const char* labelText);
Glyph ResolveGlyph(const char* labelText, HasTextureFn hasTexture, void* user);

} }
