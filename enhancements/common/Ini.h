// Small INI reader/writer for the enhanced build (enhancements.ini, and writing Settings.ini
// defaults when the launcher has not run). Keeps section and key order, comments and repeated
// keys (the game's Settings.ini repeats keys, e.g. several "Interface Accept" lines).
// Lookups are case-insensitive like the game's own reader (0x0047D810 upper-cases the file).
#pragma once

#include <string>
#include <vector>

namespace pmr { namespace enh {

class Ini
{
public:
    struct Entry
    {
        std::string key;      // empty for a comment / blank line kept verbatim in `raw`
        std::string value;
        std::string raw;
    };
    struct Section
    {
        std::string name;     // empty for lines before the first [section]
        std::vector<Entry> entries;
    };

    bool Load(const std::string& path);
    bool Save(const std::string& path) const;
    void Parse(const std::string& text);
    std::string ToString() const;

    // First value for section/key, or `def`.
    std::string Get(const std::string& section, const std::string& key, const std::string& def = "") const;
    int GetInt(const std::string& section, const std::string& key, int def) const;
    float GetFloat(const std::string& section, const std::string& key, float def) const;
    bool GetBool(const std::string& section, const std::string& key, bool def) const;
    // All values for a repeated key.
    std::vector<std::string> GetAll(const std::string& section, const std::string& key) const;

    // Replaces the first value (and removes repeats), or appends the key / section.
    void Set(const std::string& section, const std::string& key, const std::string& value);
    void SetInt(const std::string& section, const std::string& key, int value);
    void SetFloat(const std::string& section, const std::string& key, float value);
    void SetBool(const std::string& section, const std::string& key, bool value);
    // Appends one more value for a repeated key.
    void Add(const std::string& section, const std::string& key, const std::string& value);
    void RemoveSection(const std::string& section);
    // Removes every value of a key (a setting older builds wrote and this one no longer has).
    void Remove(const std::string& section, const std::string& key);

    const std::vector<Section>& Sections() const { return m_sections; }
    const Section* FindSection(const std::string& name) const;

private:
    Section* FindSectionMut(const std::string& name);
    Section& GetOrAddSection(const std::string& name);
    std::vector<Section> m_sections;
};

// Helpers shared by the config code.
bool EqualsNoCase(const std::string& a, const std::string& b);
std::string Trim(const std::string& s);
std::vector<std::string> SplitList(const std::string& s, char sep = ',');

} }
