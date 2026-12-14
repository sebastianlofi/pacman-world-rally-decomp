#include "common/Ini.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace pmr { namespace enh {

bool EqualsNoCase(const std::string& a, const std::string& b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); i++)
        if (std::toupper((unsigned char)a[i]) != std::toupper((unsigned char)b[i]))
            return false;
    return true;
}

std::string Trim(const std::string& s)
{
    size_t b = 0, e = s.size();
    while (b < e && std::isspace((unsigned char)s[b]))
        b++;
    while (e > b && std::isspace((unsigned char)s[e - 1]))
        e--;
    return s.substr(b, e - b);
}

std::vector<std::string> SplitList(const std::string& s, char sep)
{
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) {
            cur = Trim(cur);
            if (!cur.empty())
                out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    cur = Trim(cur);
    if (!cur.empty())
        out.push_back(cur);
    return out;
}

void Ini::Parse(const std::string& text)
{
    m_sections.clear();
    m_sections.push_back(Section());
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::string t = Trim(line);
        if (t.size() >= 2 && t.front() == '[' && t.back() == ']') {
            Section s;
            s.name = Trim(t.substr(1, t.size() - 2));
            m_sections.push_back(s);
            continue;
        }
        Entry e;
        e.raw = line;
        size_t eq = t.find('=');
        if (!t.empty() && t[0] != ';' && t[0] != '#' && eq != std::string::npos) {
            e.key = Trim(t.substr(0, eq));
            e.value = Trim(t.substr(eq + 1));
        }
        m_sections.back().entries.push_back(e);
    }
}

bool Ini::Load(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    std::stringstream ss;
    ss << f.rdbuf();
    Parse(ss.str());
    return true;
}

std::string Ini::ToString() const
{
    std::string out;
    for (size_t i = 0; i < m_sections.size(); i++) {
        const Section& s = m_sections[i];
        if (i > 0 || !s.name.empty())
            out += "[" + s.name + "]\n";
        for (const Entry& e : s.entries)
            out += (e.key.empty() ? e.raw : e.key + " = " + e.value) + "\n";
    }
    return out;
}

bool Ini::Save(const std::string& path) const
{
    // Write to a temporary file first so a crash never leaves a half-written config.
    std::string tmp = path + ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f)
            return false;
        f << ToString();
        if (!f)
            return false;
    }
    std::remove(path.c_str());
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}

const Ini::Section* Ini::FindSection(const std::string& name) const
{
    for (const Section& s : m_sections)
        if (EqualsNoCase(s.name, name))
            return &s;
    return nullptr;
}

Ini::Section* Ini::FindSectionMut(const std::string& name)
{
    for (Section& s : m_sections)
        if (EqualsNoCase(s.name, name))
            return &s;
    return nullptr;
}

Ini::Section& Ini::GetOrAddSection(const std::string& name)
{
    if (Section* s = FindSectionMut(name))
        return *s;
    if (m_sections.empty())
        m_sections.push_back(Section());
    Section s;
    s.name = name;
    m_sections.push_back(s);
    return m_sections.back();
}

std::string Ini::Get(const std::string& section, const std::string& key, const std::string& def) const
{
    if (const Section* s = FindSection(section))
        for (const Entry& e : s->entries)
            if (!e.key.empty() && EqualsNoCase(e.key, key))
                return e.value;
    return def;
}

std::vector<std::string> Ini::GetAll(const std::string& section, const std::string& key) const
{
    std::vector<std::string> out;
    if (const Section* s = FindSection(section))
        for (const Entry& e : s->entries)
            if (!e.key.empty() && EqualsNoCase(e.key, key))
                out.push_back(e.value);
    return out;
}

int Ini::GetInt(const std::string& section, const std::string& key, int def) const
{
    std::string v = Get(section, key);
    if (v.empty())
        return def;
    char* end = nullptr;
    long r = std::strtol(v.c_str(), &end, 0);
    return end == v.c_str() ? def : (int)r;
}

float Ini::GetFloat(const std::string& section, const std::string& key, float def) const
{
    std::string v = Get(section, key);
    if (v.empty())
        return def;
    char* end = nullptr;
    float r = std::strtof(v.c_str(), &end);
    return end == v.c_str() ? def : r;
}

bool Ini::GetBool(const std::string& section, const std::string& key, bool def) const
{
    std::string v = Get(section, key);
    if (v.empty())
        return def;
    if (v == "1" || EqualsNoCase(v, "true") || EqualsNoCase(v, "yes") || EqualsNoCase(v, "on"))
        return true;
    if (v == "0" || EqualsNoCase(v, "false") || EqualsNoCase(v, "no") || EqualsNoCase(v, "off"))
        return false;
    return def;
}

void Ini::Set(const std::string& section, const std::string& key, const std::string& value)
{
    Section& s = GetOrAddSection(section);
    bool done = false;
    for (size_t i = 0; i < s.entries.size();) {
        Entry& e = s.entries[i];
        if (!e.key.empty() && EqualsNoCase(e.key, key)) {
            if (!done) {
                e.value = value;
                done = true;
                i++;
            } else {
                s.entries.erase(s.entries.begin() + (long)i);
            }
        } else {
            i++;
        }
    }
    if (!done)
        Add(section, key, value);
}

void Ini::SetInt(const std::string& section, const std::string& key, int value)
{
    Set(section, key, std::to_string(value));
}

void Ini::SetFloat(const std::string& section, const std::string& key, float value)
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%g", value);
    Set(section, key, buf);
}

void Ini::SetBool(const std::string& section, const std::string& key, bool value)
{
    Set(section, key, value ? "1" : "0");
}

void Ini::Add(const std::string& section, const std::string& key, const std::string& value)
{
    Section& s = GetOrAddSection(section);
    Entry e;
    e.key = key;
    e.value = value;
    // Keep trailing blank lines / comments after the new key.
    size_t pos = s.entries.size();
    while (pos > 0 && s.entries[pos - 1].key.empty() && Trim(s.entries[pos - 1].raw).empty())
        pos--;
    s.entries.insert(s.entries.begin() + (long)pos, e);
}

void Ini::Remove(const std::string& section, const std::string& key)
{
    for (Section& s : m_sections) {
        if (!EqualsNoCase(s.name, section))
            continue;
        for (size_t i = 0; i < s.entries.size();) {
            if (!s.entries[i].key.empty() && EqualsNoCase(s.entries[i].key, key))
                s.entries.erase(s.entries.begin() + (long)i);
            else
                i++;
        }
    }
}

void Ini::RemoveSection(const std::string& section)
{
    for (size_t i = 0; i < m_sections.size(); i++)
        if (!m_sections[i].name.empty() && EqualsNoCase(m_sections[i].name, section)) {
            m_sections.erase(m_sections.begin() + (long)i);
            return;
        }
}

} }
