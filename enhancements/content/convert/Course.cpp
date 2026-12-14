#include "content/convert/Course.h"

#include "content/Sound.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <filesystem>

namespace fs = std::filesystem;

namespace pmr { namespace enh { namespace content {

namespace {

const uint32_t kPsxFrameSamples = 28;   // the silent frame every PSP sound starts with

std::string Lower(std::string s)
{
    for (char& c : s)
        c = (char)std::tolower((unsigned char)c);
    return s;
}

double CorrelationAt0(const std::vector<int16_t>& a, const std::vector<int16_t>& b)
{
    size_t n = std::min(a.size(), b.size());
    double sab = 0, saa = 0, sbb = 0;
    for (size_t i = 0; i < n; i++) {
        sab += (double)a[i] * b[i];
        saa += (double)a[i] * a[i];
        sbb += (double)b[i] * b[i];
    }
    if (saa <= 0 || sbb <= 0)
        return saa == sbb ? 1.0 : 0.0;
    return sab / std::sqrt(saa * sbb);
}

// Decoded PSP sound of a descriptor, leading frame dropped.
bool DecodePspSound(const PackFile::Entry& e, const SoundDesc& d, std::vector<int16_t>& out)
{
    if ((uint64_t)d.data + d.size > e.soundData.size())
        return false;
    out = DecodePsAdpcm(e.soundData.data() + d.data, d.size);
    if (out.size() >= kPsxFrameSamples)
        out.erase(out.begin(), out.begin() + kPsxFrameSamples);
    return true;
}

}   // namespace

// ---- sounds -------------------------------------------------------------------------------------

void SoundLibrary::AddPcPack(const PackFile& pc, const std::set<uint32_t>* wanted)
{
    for (const PackFile::Entry& e : pc.entries) {
        if (e.opaque)
            continue;
        for (const SoundDesc& d : ReadSounds(pc, e)) {
            uint32_t n = d.size / 2;
            if ((wanted && !wanted->count(n)) || (uint64_t)d.data + d.size > e.soundData.size())
                continue;
            Item it;
            it.pcm = ReadPcm16(e.soundData.data() + d.data, d.size, pc.bigEndian);
            it.rate = d.rate;
            bool dup = false;
            auto range = m_items.equal_range(n);
            for (auto i = range.first; i != range.second && !dup; ++i)
                dup = i->second.pcm == it.pcm;
            if (!dup)
                m_items.emplace(n, std::move(it));
        }
    }
}

const SoundLibrary::Item* SoundLibrary::Match(const std::vector<int16_t>& psp, double* correlation) const
{
    // The PSP pads a sound to whole 28-sample frames: the PC length is up to 27 samples shorter.
    const Item* best = nullptr;
    double bestCorr = 0.97;
    uint32_t n = (uint32_t)psp.size();
    auto lo = m_items.lower_bound(n >= kPsxFrameSamples - 1 ? n - (kPsxFrameSamples - 1) : 0);
    auto hi = m_items.upper_bound(n);
    for (auto it = lo; it != hi; ++it) {
        double c = CorrelationAt0(psp, it->second.pcm);
        if (c >= bestCorr) {
            bestCorr = c;
            best = &it->second;
        }
    }
    if (correlation)
        *correlation = best ? bestCorr : 0.0;
    return best;
}

bool ConvertSoundsToPc(const PackFile& pack, PackFile::Entry& e, const SoundLibrary* lib, CourseReport* rep)
{
    std::vector<SoundDesc> descs = ReadSounds(pack, e);
    for (size_t i = 0; i < descs.size(); i++) {
        SoundDesc d = descs[i];
        std::vector<int16_t> pcm;
        if (!DecodePspSound(e, d, pcm)) {
            if (rep)
                rep->problems.push_back("sound " + std::to_string(i) + ": samples out of range");
            continue;
        }
        const SoundLibrary::Item* pc = lib ? lib->Match(pcm) : nullptr;
        if (pc) {
            pcm = pc->pcm;
            d.rate = pc->rate;
            if (rep)
                rep->soundsFromPc++;
        } else if (rep) {
            rep->soundsDecoded++;
        }
        while (e.soundData.size() & 0x1F)
            e.soundData.push_back(0);
        d.data = (uint32_t)e.soundData.size();
        d.size = (uint32_t)(2 * pcm.size());
        e.soundData.resize(e.soundData.size() + d.size);
        for (size_t k = 0; k < pcm.size(); k++) {
            uint16_t u = (uint16_t)pcm[k];
            e.soundData[d.data + 2 * k] = (uint8_t)(pack.bigEndian ? u >> 8 : u);
            e.soundData[d.data + 2 * k + 1] = (uint8_t)(pack.bigEndian ? u : u >> 8);
        }
        WriteSound(pack, e, i, d);
        if (rep)
            rep->sounds++;
    }
    while (e.soundData.size() & 0x1F)
        e.soundData.push_back(0);
    return true;
}

// ---- localised strings --------------------------------------------------------------------------

bool LocTable::Load(const std::string& path)
{
    Bytes b;
    if (!ReadFileBytes(path, b))
        return false;
    return Parse(std::string(b.begin(), b.end()));
}

bool LocTable::Parse(const std::string& text)
{
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(pos, end - pos);
        pos = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        size_t eq = line.find('=');
        size_t q0 = line.find('"', eq == std::string::npos ? 0 : eq);
        size_t q1 = line.rfind('"');
        if (eq == std::string::npos || q0 == std::string::npos || q1 <= q0)
            continue;
        std::string key = line.substr(0, eq);
        while (!key.empty() && std::isspace((unsigned char)key.back()))
            key.pop_back();
        size_t ks = 0;
        while (ks < key.size() && std::isspace((unsigned char)key[ks]))
            ks++;
        key = key.substr(ks);
        if (key.empty())
            continue;
        m_map[Lower(key)] = line.substr(q0 + 1, q1 - q0 - 1);
    }
    return !m_map.empty();
}

const std::string* LocTable::Find(const std::string& key) const
{
    auto it = m_map.find(Lower(key));
    return it == m_map.end() ? nullptr : &it->second;
}

bool LocalizeStrings(const PackFile& psp, const PackFile::Entry& src, const PackFile& pc, PackFile::Entry& e, const LocTable* loc,
                     CourseReport* rep)
{
    if (src.header.size() != 0x20)
        return true;
    uint32_t n = src.H(kH_PspLocCount), table = src.H(kH_PspLocTable);
    if (!n)
        return true;
    if ((uint64_t)table + 8ull * n > e.data.size())
        return false;
    auto cstr = [&](uint32_t off) {
        std::string s;
        while (off < e.data.size() && e.data[off])
            s.push_back((char)e.data[off++]);
        return s;
    };
    for (uint32_t i = 0; i < n; i++) {
        uint32_t key = psp.Word(src, table + 8 * i), slot = psp.Word(src, table + 8 * i + 4);
        if ((uint64_t)slot + 4 > e.data.size())
            continue;
        if (!key)
            key = pc.Word(e, slot);
        if (key >= e.data.size())
            continue;
        std::string k = cstr(key);
        const std::string* v = loc ? loc->Find(k) : nullptr;
        std::string text;
        if (v) {
            text = *v;
        } else {
            text = k;   // no table: the key, readable
            std::replace(text.begin(), text.end(), '_', ' ');
            if (rep)
                rep->stringsUnknown++;
        }
        uint32_t off = (uint32_t)e.data.size();
        e.data.insert(e.data.end(), text.begin(), text.end());
        e.data.push_back(0);
        pc.SetWord(e, slot, off);   // the slot is already a relocated pointer
        if (rep)
            rep->strings++;
    }
    while (e.data.size() & 0x1F)
        e.data.push_back(0);
    return true;
}

// ---- the course ---------------------------------------------------------------------------------

bool ConvertCourseToPc(const PackFile& psp, PackFile& pc, const CourseOptions& opt, CourseReport* report, std::string* error)
{
    CourseReport rep;
    if (!ConvertPackTexturesToPc(psp, pc, &rep.textures, error, opt.textures))
        return false;
    for (size_t i = 0; i < pc.entries.size(); i++) {
        PackFile::Entry& e = pc.entries[i];
        if (e.opaque)
            continue;
        if (!LocalizeStrings(psp, psp.entries[i], pc, e, opt.loc, &rep)) {
            if (error)
                *error = "localisation table out of range";
            return false;
        }
        ModelOptions mo;
        mo.preferPc = opt.models;
        mo.pcShadowsOnly = opt.pcShadowsOnly;
        ModelReport mr;
        if (!ConvertModelsToPc(pc, e, mo, &mr, error))
            return false;
        rep.models.models += mr.models;
        rep.models.meshes += mr.meshes;
        rep.models.decoded += mr.decoded;
        rep.models.fromPc += mr.fromPc;
        rep.models.empty += mr.empty;
        rep.models.skinned += mr.skinned;
        rep.models.shadowFromPc += mr.shadowFromPc;
        rep.models.shadowDropped += mr.shadowDropped;
        rep.models.failed += mr.failed;
        rep.models.pspVertices += mr.pspVertices;
        rep.models.pcVertices += mr.pcVertices;
        rep.models.problems.insert(rep.models.problems.end(), mr.problems.begin(), mr.problems.end());
        ConvertSoundsToPc(pc, e, opt.sounds, &rep);
    }
    if (report)
        *report = rep;
    return true;
}

std::string CourseCode(const std::string& path)
{
    std::string base = fs::path(path).filename().string();
    size_t u = base.find('_');
    return u == std::string::npos ? std::string() : base.substr(0, u);
}

std::vector<std::string> PcPacksIn(const std::string& dir, const std::string& course)
{
    std::vector<std::string> out;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec))
            continue;
        if (Lower(it->path().extension().string()) == ".xpc")
            out.push_back(it->path().string());
    }
    std::string own = Lower(course + "_l1.xpc");
    std::sort(out.begin(), out.end(), [&](const std::string& a, const std::string& b) {
        bool oa = !course.empty() && Lower(fs::path(a).filename().string()) == own;
        bool ob = !course.empty() && Lower(fs::path(b).filename().string()) == own;
        if (oa != ob)
            return oa;
        return Lower(fs::path(a).filename().string()) < Lower(fs::path(b).filename().string());
    });
    return out;
}

bool BuildPcLibraries(const std::vector<std::string>& pcPacks, const PackFile& psp, PcLibraries& lib, std::string* error)
{
    std::set<std::string> texNames, modelNames;
    std::set<uint32_t> counts;
    for (const PackFile::Entry& e : psp.entries) {
        if (e.opaque)
            continue;
        for (const TexDesc& t : psp.Textures(e))
            texNames.insert(t.name);
        for (const std::string& n : ModelNames(psp, e, kShapeVersionPsp))
            modelNames.insert(n);
        for (const SoundDesc& d : ReadSounds(psp, e)) {
            std::vector<int16_t> pcm;
            if (!DecodePspSound(e, d, pcm))
                continue;
            uint32_t n = (uint32_t)pcm.size();
            for (uint32_t k = 0; k < kPsxFrameSamples && k <= n; k++)
                counts.insert(n - k);
        }
    }
    for (const std::string& path : pcPacks) {
        Bytes raw;
        PackFile pc;
        std::string err;
        if (!ReadFileBytes(path, raw) || !pc.Parse(raw, PackPlatform::PC, &err) || pc.platform != PackPlatform::PC)
            continue;
        lib.textures.AddPcPack(pc, &texNames);
        lib.models.AddPcPack(pc, &modelNames);
        lib.sounds.AddPcPack(pc, &counts);
        lib.packsRead++;
    }
    // No readable PC pack is not an error: everything is then decoded from the PSP (shadow meshes,
    // which only the PC packs have, are left out).
    (void)error;
    return true;
}

bool ConvertCourseFile(const std::string& pspPath, const std::string& outPath, const std::string& pcDir, const std::string& locPath,
                       CourseReport* report, std::string* error)
{
    Bytes raw;
    PackFile psp;
    if (!ReadFileBytes(pspPath, raw)) {
        if (error)
            *error = "cannot read " + pspPath;
        return false;
    }
    if (!psp.Parse(raw, PackPlatform::PSP, error))
        return false;
    if (psp.platform != PackPlatform::PSP) {
        if (error)
            *error = pspPath + " is not a PSP pack";
        return false;
    }
    raw.clear();
    raw.shrink_to_fit();
    PcLibraries lib;
    if (!pcDir.empty() && !BuildPcLibraries(PcPacksIn(pcDir, CourseCode(pspPath)), psp, lib, error))
        return false;
    LocTable loc;
    bool haveLoc = !locPath.empty() && loc.Load(locPath);
    CourseOptions opt;
    opt.textures = &lib.textures;
    opt.models = &lib.models;
    opt.sounds = &lib.sounds;
    opt.loc = haveLoc ? &loc : nullptr;
    PackFile pc;
    if (!ConvertCourseToPc(psp, pc, opt, report, error))
        return false;
    Bytes out;
    if (!pc.Write(out, error))
        return false;
    std::error_code ec;
    if (fs::path(outPath).has_parent_path())
        fs::create_directories(fs::path(outPath).parent_path(), ec);
    std::string tmp = outPath + ".tmp";
    if (!WriteFileBytes(tmp, out)) {
        if (error)
            *error = "cannot write " + outPath;
        return false;
    }
    fs::rename(tmp, outPath, ec);
    if (ec) {
        fs::remove(outPath, ec);
        fs::rename(tmp, outPath, ec);
    }
    if (ec && error)
        *error = "cannot write " + outPath;
    return !ec;
}

} } }
