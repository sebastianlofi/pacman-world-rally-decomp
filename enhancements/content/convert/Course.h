// PSP course pack -> PC course pack (content/README.md): the whole converter.
//
// Stages, in order (formats in content/FORMATS.md):
//   1. container + textures   ConvertPackTexturesToPc (PC texture by name from the player's PC
//                             packs, else the PSP texture decoded to RGBA8)
//   2. localised strings      the PSP's localisation table (entry header words 20 / 21; PSP
//                             DataPack_Base::Localize 0x00116E38) is resolved at conversion time
//                             with the English table (LOC/PMR.eng): the PC has no such table and
//                             reads the strings as they are
//   3. models                 ConvertModelsToPc (GE vertices -> PC float arrays; PC meshes by name)
//   4. sounds                 PlayStation ADPCM -> 16-bit PCM (the leading silent frame dropped);
//                             a PC sound with the same samples (same length, correlation >= 0.97)
//                             from the player's PC packs is taken instead
// Everything else in the data section (level header, collision, placements, scripts, paths,
// volumes, motion tracks, shader definitions) is the same structure on both versions and stays
// byte for byte where it is: the conversion only appends to the data section, so no offset
// changes and no fix-ups of existing pointers are needed.
#pragma once

#include "content/Convert.h"
#include "content/convert/Models.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

// PC sounds by length, for the "same samples" match.
class SoundLibrary
{
public:
    struct Item
    {
        std::vector<int16_t> pcm;
        uint32_t rate = 0;
    };
    // Adds the sounds of a PC pack whose sample count is in `wantedCounts` (all if null).
    void AddPcPack(const PackFile& pc, const std::set<uint32_t>* wantedCounts = nullptr);
    // The PC sound with the samples of `psp` (decoded, leading frame dropped), or null.
    const Item* Match(const std::vector<int16_t>& psp, double* correlation = nullptr) const;
    size_t Size() const { return m_items.size(); }
private:
    std::multimap<uint32_t, Item> m_items;   // by sample count
};

// The PSP text table (LOC/PMR.*: lines `key = "value"`), looked up without case like the PSP's
// Localization::Localize 0x00102EE0.
class LocTable
{
public:
    bool Load(const std::string& path);
    bool Parse(const std::string& text);
    const std::string* Find(const std::string& key) const;
    size_t Size() const { return m_map.size(); }
private:
    std::map<std::string, std::string> m_map;   // lower-case key
};

struct PcLibraries
{
    TextureLibrary textures;
    ModelLibrary models;
    SoundLibrary sounds;
    unsigned packsRead = 0;
};

// Reads the PC packs `pcPacks` (in order: the first one with a name wins) and keeps the
// textures, models and sounds the PSP pack `psp` can use.
bool BuildPcLibraries(const std::vector<std::string>& pcPacks, const PackFile& psp, PcLibraries& lib, std::string* error = nullptr);
// The PC packs of a game folder (*.xpc), the course's own L1 pack (`course`, e.g. "CG") first.
std::vector<std::string> PcPacksIn(const std::string& dir, const std::string& course = std::string());

struct CourseOptions
{
    const TextureLibrary* textures = nullptr;
    const ModelLibrary* models = nullptr;
    bool pcShadowsOnly = false;    // models: from the PC only shadow meshes (oracle: tests the decoder)
    const SoundLibrary* sounds = nullptr;
    const LocTable* loc = nullptr;
};

struct CourseReport
{
    ConvertReport textures;
    ModelReport models;
    unsigned sounds = 0, soundsFromPc = 0, soundsDecoded = 0;
    unsigned strings = 0, stringsUnknown = 0;
    std::vector<std::string> problems;
};

bool ConvertSoundsToPc(const PackFile& pack, PackFile::Entry& e, const SoundLibrary* lib, CourseReport* report);
bool LocalizeStrings(const PackFile& psp, const PackFile::Entry& src, const PackFile& pc, PackFile::Entry& e, const LocTable* loc,
                     CourseReport* report);

bool ConvertCourseToPc(const PackFile& psp, PackFile& pc, const CourseOptions& opt, CourseReport* report = nullptr,
                       std::string* error = nullptr);

// File to file, with the libraries from `pcDir` (the player's PC game data; empty = none) and the
// text table `locPath` (empty = keys shown with spaces).
bool ConvertCourseFile(const std::string& pspPath, const std::string& outPath, const std::string& pcDir, const std::string& locPath,
                       CourseReport* report = nullptr, std::string* error = nullptr);

// "CG" from ".../CG_L2.xpp".
std::string CourseCode(const std::string& path);

} } }
