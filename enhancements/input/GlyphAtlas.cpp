#include "input/GlyphAtlas.h"
#include "common/Ini.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <numeric>

namespace pmr { namespace enh {

void GlyphAtlas::Clear()
{
    m_width = m_height = 0;
    m_names.clear();
    m_rects.clear();
    rgba.clear();
}

bool GlyphAtlas::Parse(const Ini& ini)
{
    Clear();
    int w = ini.GetInt("Atlas", "Width", 0), h = ini.GetInt("Atlas", "Height", 0);
    const Ini::Section* glyphs = ini.FindSection("Glyphs");
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384 || !glyphs)
        return false;
    std::vector<std::pair<std::string, GlyphAtlasRect>> entries;
    for (const auto& e : glyphs->entries) {
        GlyphAtlasRect r;
        if (std::sscanf(e.value.c_str(), "%d , %d , %d , %d", &r.x, &r.y, &r.w, &r.h) != 4)
            return false;
        if (r.x < 0 || r.y < 0 || r.w <= 0 || r.h <= 0 || r.x + r.w > w || r.y + r.h > h)
            return false;
        entries.emplace_back(e.key, r);
    }
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    m_width = w;
    m_height = h;
    for (const auto& e : entries) {
        m_names.push_back(e.first);
        m_rects.push_back(e.second);
    }
    return true;
}

const GlyphAtlasRect* GlyphAtlas::Find(const char* name) const
{
    if (!name || !*name)
        return nullptr;
    if (std::strncmp(name, "glyphs/", 7) == 0)
        name += 7;
    auto it = std::lower_bound(m_names.begin(), m_names.end(), name,
                               [](const std::string& a, const char* b) { return std::strcmp(a.c_str(), b) < 0; });
    if (it == m_names.end() || *it != name)
        return nullptr;
    return &m_rects[(size_t)(it - m_names.begin())];
}

void GlyphAtlas::UV(const GlyphAtlasRect& r, float* u0, float* v0, float* u1, float* v1) const
{
    float iw = m_width > 0 ? 1.0f / (float)m_width : 0.0f, ih = m_height > 0 ? 1.0f / (float)m_height : 0.0f;
    *u0 = (float)r.x * iw;
    *v0 = (float)r.y * ih;
    *u1 = (float)(r.x + r.w) * iw;
    *v1 = (float)(r.y + r.h) * ih;
}

} }
