// pmr_pack_census: the relocation census and the 64-bit translation check on the player's own PC packs.
//
//   pmr_pack_census census [-v] <pack.xpc | directory>...    every relocated slot accounted for (PackCensus.h)
//   pmr_pack_census translate <pack.xpc>...                  translate the typed records of every entry into this
//                                                            build's structs and compare them field by field with
//                                                            the file (PackTranslate.h)
//
// Game data is read only; nothing is written.
#include "port/PackCensus.h"
#include "port/PackRoots.h"
#include "port/PackSchema.h"
#include "port/PackTranslate.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace pmr::enh;

namespace {

std::vector<std::string> Expand(const std::vector<std::string>& args)
{
    std::vector<std::string> out;
    for (const std::string& a : args) {
        std::error_code ec;
        if (std::filesystem::is_directory(a, ec)) {
            std::vector<std::string> v;
            for (auto& de : std::filesystem::directory_iterator(a, ec)) {
                std::string ext = de.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext == ".xpc")
                    v.push_back(de.path().string());
            }
            std::sort(v.begin(), v.end());
            out.insert(out.end(), v.begin(), v.end());
        } else
            out.push_back(a);
    }
    return out;
}

bool Load(const std::string& path, content::PackFile& pf)
{
    content::Bytes b;
    std::string err;
    if (!content::ReadFileBytes(path, b) || !pf.Parse(b, content::PackPlatform::PC, &err)) {
        fprintf(stderr, "%s: cannot read (%s)\n", path.c_str(), err.c_str());
        return false;
    }
    return true;
}

std::string Base(const std::string& p) { return std::filesystem::path(p).filename().string(); }

std::string Num(uint64_t v)
{
    std::string s = std::to_string(v);
    for (int i = (int)s.size() - 3; i > 0; i -= 3)
        s.insert((size_t)i, ",");
    return s;
}

int Census(const std::vector<std::string>& files, bool verbose)
{
    std::map<std::string, port::CensusGroup> all;
    std::map<std::string, uint64_t> allCovered, allRecords;
    uint64_t slots = 0, covered = 0, cross = 0, errors = 0, missing = 0, entries = 0;
    uint64_t tf = 0, tft = 0, lk = 0, lkt = 0, sr = 0, srt = 0;
    for (const std::string& path : files) {
        content::PackFile pf;
        if (!Load(path, pf))
            return 1;
        for (const content::PackFile::Entry& e : pf.entries) {
            std::string name = Base(path) + " " + std::to_string(e.group) + "/" + std::to_string(e.id);
            port::CensusResult r = port::RunCensus(e, name, port::PackKind(Base(path)));
            printf("%s\n", port::CensusSummaryLine(r).c_str());
            if (verbose) {
                std::vector<std::pair<std::string, port::CensusGroup>> g(r.unknown.begin(), r.unknown.end());
                std::sort(g.begin(), g.end(), [](auto& a, auto& b) { return a.second.slots > b.second.slots; });
                for (auto& x : g)
                    printf("    unknown %8s slots %6s objects  %s\n", Num(x.second.slots).c_str(),
                           Num(x.second.objects).c_str(), x.first.c_str());
                for (auto& s : r.errorSamples)
                    printf("    error: %s\n", s.c_str());
            }
            entries++;
            slots += r.slots;
            covered += r.covered;
            cross += r.crossSlots;
            errors += r.errors;
            missing += r.missingMember;
            tf += r.texFixups; tft += r.texFixupsTyped;
            lk += r.links; lkt += r.linksTyped;
            sr += r.soundRelocs; srt += r.soundRelocsTyped;
            for (auto& x : r.unknown) {
                all[x.first].slots += x.second.slots;
                all[x.first].objects += x.second.objects;
                if (all[x.first].example.empty())
                    all[x.first].example = x.second.example;
            }
            for (auto& x : r.coveredByType)
                allCovered[x.first] += x.second;
            for (auto& x : r.recordsByType)
                allRecords[x.first] += x.second;
        }
    }
    printf("\n%s packs, %s entries: %s relocated slots (%s cross-pack), covered %s (%.2f %%), unknown %s, "
           "of which %s on missing members; %s errors\n",
           Num(files.size()).c_str(), Num(entries).c_str(), Num(slots).c_str(), Num(cross).c_str(), Num(covered).c_str(),
           slots ? 100.0 * (double)covered / (double)slots : 0.0, Num(slots - covered).c_str(), Num(missing).c_str(),
           Num(errors).c_str());
    printf("texture fixups in typed records %s / %s, shader links on typed meshes %s / %s, sound relocations on "
           "descriptors %s / %s\n\n", Num(tft).c_str(), Num(tf).c_str(), Num(lkt).c_str(), Num(lk).c_str(),
           Num(srt).c_str(), Num(sr).c_str());
    printf("Typed records (records, slots covered):\n");
    for (auto& x : allRecords)
        printf("  %-34s %10s %10s\n", x.first.c_str(), Num(x.second).c_str(), Num(allCovered[x.first]).c_str());
    printf("\nUnknown slots by the typed member / root that reaches them (record types to type next):\n");
    std::vector<std::pair<std::string, port::CensusGroup>> g(all.begin(), all.end());
    std::sort(g.begin(), g.end(), [](auto& a, auto& b) { return a.second.slots > b.second.slots; });
    for (auto& x : g)
        printf("  %10s slots %8s objects  %s%s%s\n", Num(x.second.slots).c_str(), Num(x.second.objects).c_str(),
               x.first.c_str(), verbose ? "   e.g. " : "", verbose ? x.second.example.c_str() : "");
    return 0;
}

// The packs a cross-pack pointer fixup refers to (an entry's slots: gShared.xpc, Kart.xpc), each one's group-8 entry
// translated once, by lower-case file name.
struct SlotPacks
{
    struct Shared
    {
        content::PackFile pf;
        const content::PackFile::Entry* e = nullptr;
        std::unique_ptr<port::PackTranslator> tr;
    };
    std::map<std::string, std::unique_ptr<Shared>> packs;

    static std::string Lower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        return s;
    }
    port::PackTranslator* Get(const std::string& folder, const std::string& name)
    {
        std::string key = Lower(name);
        auto it = packs.find(key);
        if (it != packs.end())
            return it->second ? it->second->tr.get() : nullptr;
        std::unique_ptr<Shared>& s = packs[key];
        std::error_code ec;
        for (auto& de : std::filesystem::directory_iterator(folder.empty() ? "." : folder, ec)) {
            if (Lower(de.path().filename().string()) != key && Lower(de.path().stem().string()) != key)
                continue;
            std::unique_ptr<Shared> n(new Shared);
            if (!Load(de.path().string(), n->pf))
                break;
            for (const content::PackFile::Entry& e : n->pf.entries)
                if (e.group == 8 && !e.opaque) {
                    n->e = &e;
                    n->tr.reset(new port::PackTranslator(e));
                    n->tr->TranslateKnownRoots(port::RootsOf(e, de.path().filename().string()).dataType);
                    s = std::move(n);
                    break;
                }
            break;
        }
        return s ? s->tr.get() : nullptr;
    }
    // Word `index` of the slot pack's data as its translation made it (a model of its root table).
    void* Resolve(const std::string& folder, const content::PackFile::Entry& e, uint32_t id, uint32_t index, int type)
    {
        for (int k = 0; k < 2; k++) {
            if (e.H(23 + 5 * k) != id)
                continue;
            char name[13] = {};
            for (int w = 0; w < 3; w++)
                for (int b = 0; b < 4; b++)
                    name[4 * w + b] = (char)(e.H(20 + 5 * k + w) >> (8 * b));
            port::PackTranslator* tr = Get(folder, name);
            if (!tr)
                return nullptr;
            void* p = tr->RootTarget(index, type);
            return p == (void*)-1 ? nullptr : p;
        }
        return nullptr;
    }
};

int Translate(const std::vector<std::string>& files)
{
    int bad = 0;
    SlotPacks slots;
    uint64_t cross = 0, crossResolved = 0;
    for (const std::string& path : files) {
        content::PackFile pf;
        if (!Load(path, pf))
            return 1;
        std::string folder = std::filesystem::path(path).parent_path().string();
        for (const content::PackFile::Entry& e : pf.entries) {
            port::TranslateStats st;
            port::PackTranslator t(e);
            t.SetCrossResolver([&slots, &folder, &e](uint32_t id, uint32_t index, int type) {
                return slots.Resolve(folder, e, id, index, type);
            });
            t.TranslateKnownRoots(port::RootsOf(e, Base(path)).dataType);
            t.Verify(st);
            cross += st.crossSlots;
            crossResolved += st.crossResolved;
            printf("%s %u/%u: %s records translated (%s bytes native), %s fields compared, %s mismatches; models %s "
                   "(by records %s), meshes %s, vertices %s; texture fixups applied %s / %s; conflicts %s; cross-pack "
                   "on typed members %s / %s\n",
                   Base(path).c_str(), e.group, e.id, Num(st.records).c_str(), Num(st.nativeBytes).c_str(),
                   Num(st.fields).c_str(), Num(st.mismatches).c_str(), Num(st.models).c_str(), Num(st.modelsByRecords).c_str(),
                   Num(st.meshes).c_str(), Num(st.vertices).c_str(), Num(st.texFixupsApplied).c_str(),
                   Num(st.texFixups).c_str(), Num(st.conflicts).c_str(), Num(st.crossResolved).c_str(),
                   Num(st.crossSlots).c_str());
            for (auto& s : st.samples)
                printf("    %s\n", s.c_str());
            if (st.mismatches)
                bad = 1;
        }
    }
    printf("cross-pack fixups on typed members resolved %s / %s\n", Num(crossResolved).c_str(), Num(cross).c_str());
    printf("pointer size %u: %s\n", (unsigned)sizeof(void*), bad ? "MISMATCHES" : "all fields equal");
    return bad;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s census [-v] <pack|dir>... | translate <pack|dir>...\n", argv[0]);
        return 2;
    }
    std::string cmd = argv[1];
    bool verbose = false;
    std::vector<std::string> args;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "-v"))
            verbose = true;
        else
            args.push_back(argv[i]);
    }
    std::vector<std::string> files = Expand(args);
    if (cmd == "census")
        return Census(files, verbose);
    if (cmd == "translate")
        return Translate(files);
    fprintf(stderr, "unknown command %s\n", cmd.c_str());
    return 2;
}
