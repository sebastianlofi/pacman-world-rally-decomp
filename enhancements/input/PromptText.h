// Button prompts inside the game's text.
//
// How the original shows prompts (found by decoding the PC font textures, see input/GLYPHS.md): the localised strings contain two placeholder characters, '{' and '}', and the
// per-platform "Paccb" fonts draw platform art at those characters. The font charset of the
// prompt fonts (style 1 of the English set at 0x00501B44, used by Gfx::FontManager::Add,
// 0x004BE030) ends in "@#$^{}": '@' '#' '$' are the (R) (C) (TM) marks, '^' is empty, and
//   '{'  = the confirm button   (PC fonts font_32x32_Paccb*_PC: an Enter key cap)
//   '}'  = the back button      (PC fonts: an Esc key cap)
// e.g. "Press { to Return to Main Menu" in the PC level packs. The GameCube, PS2, PSP and PC
// builds share this charset (the Xbox prototype does not have the two characters); their fonts
// draw A / B (GameCube), Cross / Triangle (PS2), Cross / Circle (PSP) there (input/GLYPHS.md).
//
// Enhanced build: the prompt characters follow the player's actual bindings and device.
//   - keyboard with Interface Accept on RETURN and Interface Back on ESCAPE (the defaults): the
//     original key-cap art stays (the characters are left alone);
//   - keyboard with other keys: the key name as text ("SPACE");
//   - gamepad: the label printed on the bound button ("A", "B", "Cross", "Circle", ...), as
//     original art where the player's data has it (input/Glyphs.h), otherwise as text in the
//     game's font.
// ExpandPrompts() does the text part; the art part is the glyph-resolve hook (game/PromptArt.h,
// hooks/15-glyph-resolve.patch): a placeholder whose generated glyph is in the loaded atlas stays in
// the text, so the font keeps its cell, and the image is drawn there.
#pragma once

#include "input/Bindings.h"
#include "input/PadState.h"

#include <string>

namespace pmr { namespace enh {

const char kPromptAccept = '{';
const char kPromptBack = '}';
// Printed for a prompt whose action has nothing bound on the player's device (players 2-4 start unbound;
// a keyboard-only player without keys). Upper case: the prompt fonts' charset has no lower-case letters.
extern const char* const kPromptUnbound;   // "UNBOUND"

struct PromptGlyphs
{
    // Text to print instead of the placeholder; null = keep the placeholder (original art).
    const char* Accept() const { return acceptOriginal ? nullptr : accept; }
    const char* Back() const { return backOriginal ? nullptr : back; }
    void SetAccept(const char* text);
    void SetBack(const char* text);
    // Generated glyph image for the placeholder ("xbox_A", "kb_SPACE"; input/Glyphs.h names
    // without "glyphs/"); null = none (text label, or the original art when *Original).
    const char* AcceptArt() const { return acceptOriginal || !acceptArt[0] ? nullptr : acceptArt; }
    const char* BackArt() const { return backOriginal || !backArt[0] ? nullptr : backArt; }
    void SetAcceptArt(const std::string& glyphName);
    void SetBackArt(const std::string& glyphName);

    bool acceptOriginal = true;
    bool backOriginal = true;
    char accept[24] = {};
    char back[24] = {};
    char acceptArt[40] = {};
    char backArt[40] = {};
};

// Keyboard player: `set` is that player's keyboard binding set. The art names are the key caps
// (KeyGlyphName), the pad's the button glyphs (PadGlyphName, after the face mapping).
PromptGlyphs PromptGlyphsForKeyboard(const BindingSet& set);
// Gamepad player: label of the first button bound to Interface Accept / Interface Back, after
// the face mapping (so a Switch Pro in ByLabel mode shows "A" for confirm).
PromptGlyphs PromptGlyphsForPad(const BindingSet& set, const PadState& pad, FaceMapping mapping);

// Replaces the placeholders. A label longer than one character gets a space on each side unless
// the neighbour already is one ("Press{to" -> "Press SPACE to").
std::string ExpandPrompts(const char* text, const PromptGlyphs& g);
// True if the text contains a prompt placeholder (cheap test for the hook).
bool HasPrompt(const char* text);

} }
