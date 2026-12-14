#include "game/PromptArt.h"
#include "game/DevLog.h"

#include <algorithm>
#include <cstring>
#include <set>
#include <string>

namespace pmr { namespace enh {

const GlyphAtlasRect* PromptArt::ArtFor(unsigned c, const PromptGlyphs& g) const
{
    if (!m_atlas)
        return nullptr;
    const char* name = c == (unsigned char)kPromptAccept ? g.AcceptArt() : (c == (unsigned char)kPromptBack ? g.BackArt() : nullptr);
    return name ? m_atlas->Find(name) : nullptr;
}

template <typename Ch>
const void* PromptArt::ResolveT(const Ch* text, bool keepArt, const PromptGlyphs& g, std::basic_string<Ch>& buf)
{
    bool any = false;
    for (const Ch* p = text; *p; p++)
        if (*p == (Ch)kPromptAccept || *p == (Ch)kPromptBack)
            any = true;
    if (!any)
        return text;
    buf.clear();
    bool changed = false;
    for (const Ch* p = text; *p; p++) {
        unsigned c = (unsigned)*p;
        const char* label = c == (unsigned char)kPromptAccept ? g.Accept() : (c == (unsigned char)kPromptBack ? g.Back() : nullptr);
        if (c > 0x7F || !label || (keepArt && HasArt(c, g))) {
            buf += *p;   // ordinary character, original art, or an image drawn in the cell
            continue;
        }
        // Same spacing rule as ExpandPrompts: a word gets a space on each side unless one is there.
        bool word = std::strlen(label) > 1;
        if (word && !buf.empty() && buf.back() != (Ch)' ')
            buf += (Ch)' ';
        for (const char* l = label; *l; l++)
            buf += (Ch)(unsigned char)*l;
        if (word && p[1] && p[1] != (Ch)' ')
            buf += (Ch)' ';
        changed = true;
    }
    return changed ? (const void*)buf.c_str() : (const void*)text;
}

namespace {

// Developer log (game/DevLog.h): each distinct prompt text with a placeholder and what it became,
// "prompt-text <in> -> <out> [art]" ('{' = confirm, '}' = back kept for an image or the original art), and each
// distinct glyph image queued for a cell, "glyph-draw <{|}> <atlas name>".
bool FirstTime(const std::string& key)
{
    static std::set<std::string> s_seen;
    return s_seen.size() < 4096 && s_seen.insert(key).second;
}

template <typename Ch>
std::string Narrow(const Ch* t)
{
    std::string s;
    for (; t && *t && s.size() < 200; t++)
        s += (unsigned)*t < 0x80 ? (char)*t : '?';
    return s;
}

}

const void* PromptArt::Resolve(const void* text, bool wide, bool keepArt, const PromptGlyphs& g)
{
    if (!text)
        return text;
    const void* out = wide ? ResolveT((const char16_t*)text, keepArt, g, m_wide)
                           : ResolveT((const char*)text, keepArt, g, m_narrow);
    if (devlog::Enabled()) {
        std::string in = wide ? Narrow((const char16_t*)text) : Narrow((const char*)text);
        if (in.find('{') != std::string::npos || in.find('}') != std::string::npos) {
            std::string res = wide ? Narrow((const char16_t*)out) : Narrow((const char*)out);
            std::string line = in + " -> " + res + (keepArt ? " [art]" : "");
            if (FirstTime(line))
                devlog::Printf("prompt-text %s", line.c_str());
        }
    }
    return out;
}

void PromptArt::Queue(unsigned c, const PromptGlyphs& g, const float cell[4], float scaleX, float scaleY, float originX,
                      float originY)
{
    const GlyphAtlasRect* r = CanDraw() ? ArtFor(c, g) : nullptr;
    if (!r || m_queue.size() >= 256)
        return;
    float x0 = std::min(cell[0], cell[2]) * scaleX + originX, x1 = std::max(cell[0], cell[2]) * scaleX + originX;
    float y0 = std::min(cell[1], cell[3]) * scaleY + originY, y1 = std::max(cell[1], cell[3]) * scaleY + originY;
    float cellW = x1 - x0, cellH = y1 - y0;
    if (cellW <= 0.0f || cellH <= 0.0f)
        return;
    float h = cellH, w = cellH * (float)r->w / (float)r->h;
    if (w > cellW * 2.0f) {
        w = cellW * 2.0f;
        h = w * (float)r->h / (float)r->w;
    }
    PromptArtQuad q;
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    q.x0 = cx - w * 0.5f;
    q.x1 = cx + w * 0.5f;
    q.y0 = cy - h * 0.5f;
    q.y1 = cy + h * 0.5f;
    m_atlas->UV(*r, &q.u0, &q.v0, &q.u1, &q.v1);
    // The same image at the same place this frame (another visible pass of the same text, e.g. a fading glow
    // printed over it) is drawn once.
    for (const PromptArtQuad& o : m_queue)
        if (o.x0 == q.x0 && o.y0 == q.y0 && o.x1 == q.x1 && o.y1 == q.y1 && o.u0 == q.u0 && o.v0 == q.v0)
            return;
    m_queue.push_back(q);
    if (devlog::Enabled()) {
        const char* name = c == (unsigned char)kPromptAccept ? g.AcceptArt() : g.BackArt();
        std::string line = std::string(1, (char)c) + " " + (name ? name : "?");
        if (FirstTime("draw " + line))
            devlog::Printf("glyph-draw %s", line.c_str());
    }
}

std::vector<PromptArtQuad> PromptArt::Take()
{
    devlog::NextFrame();   // the runtime takes the queue once per presented frame: the content log's frame number
    std::vector<PromptArtQuad> out;
    out.swap(m_queue);
    return out;
}

} }
