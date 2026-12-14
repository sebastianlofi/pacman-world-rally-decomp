#include "input/PromptText.h"
#include "common/Ini.h"
#include "input/Glyphs.h"
#include "game/DevLog.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>

namespace pmr { namespace enh {

static const Binding* FirstOf(const BindingSet& set, Action a, Binding::Kind kind)
{
    for (const Binding& b : set.actions[(int)a])
        if (b.kind == kind)
            return &b;
    return nullptr;
}

static bool Bound(const BindingSet& set, Action a, const char* key)
{
    for (const Binding& b : set.actions[(int)a])
        if (b.kind == Binding::Key && EqualsNoCase(b.keyName, key))
            return true;
    return false;
}

const char* const kPromptUnbound = "UNBOUND";

void PromptGlyphs::SetAccept(const char* text)
{
    std::snprintf(accept, sizeof(accept), "%s", text ? text : kPromptUnbound);
    acceptOriginal = false;
}

void PromptGlyphs::SetBack(const char* text)
{
    std::snprintf(back, sizeof(back), "%s", text ? text : kPromptUnbound);
    backOriginal = false;
}

static std::string ArtName(const std::string& texture)
{
    const char* prefix = "glyphs/";
    return texture.compare(0, 7, prefix) == 0 ? texture.substr(7) : texture;
}

void PromptGlyphs::SetAcceptArt(const std::string& glyphName)
{
    std::snprintf(acceptArt, sizeof(acceptArt), "%s", ArtName(glyphName).c_str());
}

void PromptGlyphs::SetBackArt(const std::string& glyphName)
{
    std::snprintf(backArt, sizeof(backArt), "%s", ArtName(glyphName).c_str());
}

// Developer log (game/DevLog.h): the prompt glyphs a player's device gives, when they change (keyed by the binding
// set, one per player and device kind): "prompt-glyphs <device> accept <label> art <name> back <label> art <name>"
// ("original" = the game's own key cap art, "UNBOUND" = nothing bound).
static void LogGlyphs(const void* set, const char* device, const PromptGlyphs& g)
{
    if (!devlog::Enabled())
        return;
    char line[400];
    std::snprintf(line, sizeof line, "%s accept %s art %s back %s art %s", device,
                  g.acceptOriginal ? "original" : g.accept[0] ? g.accept : "?", g.AcceptArt() ? g.AcceptArt() : "-",
                  g.backOriginal ? "original" : g.back[0] ? g.back : "?", g.BackArt() ? g.BackArt() : "-");
    static std::map<const void*, std::string> s_last;
    std::string& last = s_last[set];
    if (last != line) {
        last = line;
        devlog::Printf("prompt-glyphs %s", line);
    }
}

static PromptGlyphs PromptGlyphsForKeyboardImpl(const BindingSet& set);
static PromptGlyphs PromptGlyphsForPadImpl(const BindingSet& set, const PadState& pad, FaceMapping mapping);

PromptGlyphs PromptGlyphsForKeyboard(const BindingSet& set)
{
    PromptGlyphs g = PromptGlyphsForKeyboardImpl(set);
    LogGlyphs(&set, "keyboard", g);
    return g;
}

PromptGlyphs PromptGlyphsForPad(const BindingSet& set, const PadState& pad, FaceMapping mapping)
{
    PromptGlyphs g = PromptGlyphsForPadImpl(set, pad, mapping);
    if (devlog::Enabled()) {
        char dev[160];
        std::snprintf(dev, sizeof dev, "pad family %s (%04X:%04X \"%s\") mapping %s", ControllerFamilyName(pad.info.family),
                      pad.vendor, pad.product, pad.name, mapping == FaceMapping::ByLabel ? "by-label" : "by-position");
        LogGlyphs(&set, dev, g);
    }
    return g;
}

static PromptGlyphs PromptGlyphsForKeyboardImpl(const BindingSet& set)
{
    PromptGlyphs g;
    if (!Bound(set, Action::InterfaceAccept, "RETURN")) {
        const Binding* b = FirstOf(set, Action::InterfaceAccept, Binding::Key);
        g.SetAccept(b ? b->keyName.c_str() : nullptr);
        if (b)
            g.SetAcceptArt(KeyGlyphName(b->keyName.c_str()));
    }
    if (!Bound(set, Action::InterfaceBack, "ESCAPE")) {
        const Binding* b = FirstOf(set, Action::InterfaceBack, Binding::Key);
        g.SetBack(b ? b->keyName.c_str() : nullptr);
        if (b)
            g.SetBackArt(KeyGlyphName(b->keyName.c_str()));
    }
    return g;
}

static const char* PadLabel(const PadState& pad, PadButton physical)
{
    int i = (int)physical;
    if (i >= 0 && i < 4 && pad.faceLabels[i] != FaceLabel::Unknown)
        return LabelText(pad.faceLabels[i]);
    const char* l = ButtonLabel(pad.info.family, pad.info.variant, physical);
    return l ? l : PadButtonName(physical);
}

static PromptGlyphs PromptGlyphsForPadImpl(const BindingSet& set, const PadState& pad, FaceMapping mapping)
{
    PromptGlyphs g;
    const Binding* a = FirstOf(set, Action::InterfaceAccept, Binding::Button);
    const Binding* b = FirstOf(set, Action::InterfaceBack, Binding::Button);
    g.SetAccept(a ? PadLabel(pad, ApplyFaceMapping(a->button, pad.info.family, mapping)) : nullptr);
    g.SetBack(b ? PadLabel(pad, ApplyFaceMapping(b->button, pad.info.family, mapping)) : nullptr);
    if (a)
        g.SetAcceptArt(PadGlyphName(pad.info.family, pad.info.variant, *a, mapping, pad.faceLabels));
    if (b)
        g.SetBackArt(PadGlyphName(pad.info.family, pad.info.variant, *b, mapping, pad.faceLabels));
    return g;
}

bool HasPrompt(const char* text)
{
    return text && (std::strchr(text, kPromptAccept) || std::strchr(text, kPromptBack));
}

std::string ExpandPrompts(const char* text, const PromptGlyphs& g)
{
    std::string out;
    if (!text)
        return out;
    for (const char* p = text; *p; p++) {
        const char* rep = *p == kPromptAccept ? g.Accept() : (*p == kPromptBack ? g.Back() : nullptr);
        if (!rep) {
            out += *p;
            continue;
        }
        bool word = std::strlen(rep) > 1;
        if (word && !out.empty() && out.back() != ' ')
            out += ' ';
        out += rep;
        if (word && p[1] && p[1] != ' ')
            out += ' ';
    }
    return out;
}

} }
