#include "port/PackCensus.h"

#include "port/PackRoots.h"
#include "port/PackSchema.h"
#include "port/PackSchema_Course.h"
#include "port/PackTranslate.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace pmr { namespace enh { namespace port {

using content::PackFile;

namespace {

struct Walker
{
    const PackFile::Entry& e;
    const uint8_t* d;
    uint32_t size;
    CensusResult& r;
    std::unordered_map<uint32_t, bool> slots;           // offset -> cross-pack
    std::unordered_map<uint32_t, int> covered;          // slot -> record type
    std::unordered_set<uint64_t> visited;               // type << 32 | offset
    std::unordered_map<uint64_t, uint32_t> passed;      // type << 32 | offset -> count from the pointing record
    std::map<uint32_t, std::pair<uint32_t, int>> extents;   // start -> (end, type)
    std::vector<std::pair<uint32_t, std::string>> opaque;   // untyped targets of typed members / roots, in order
    struct Item { int type; uint32_t off; };
    std::deque<Item> queue;

    std::string kind;       // label prefix: "<pack kind> <group>"
    std::string packKind;   // PackKind() of the file
    Walker(const PackFile::Entry& en, CensusResult& res, const std::string& k, const std::string& pk)
        : e(en), d(en.data.data()), size((uint32_t)en.data.size()), r(res), kind(k), packKind(pk) {}

    uint32_t Word(uint32_t o) const { return o + 4 <= size ? content::Le32(d + o) : 0; }

    void Error(const std::string& s)
    {
        r.errors++;
        if (r.errorSamples.size() < 12)
            r.errorSamples.push_back(s);
    }

    uint32_t Count(int type, uint32_t off, int countOff)
    {
        if (countOff == kCountFromParent) {
            auto it = passed.find(((uint64_t)type << 32) | off);
            return it != passed.end() ? it->second : 0;
        }
        if (countOff < 0)
            return 1;
        const PackField* f = FieldAt(type, (uint32_t)countOff);
        if (!f)
            return 0;
        uint32_t o = off + (uint32_t)countOff;
        if (o + f->fileSize > size)
            return 0;
        return f->fileSize == 1 ? d[o] : f->fileSize == 2 ? content::Le16(d + o) : content::Le32(d + o);
    }

    void Push(int type, uint32_t off) { queue.push_back({type, off}); }

    void Visit(int type, uint32_t off)
    {
        const PackRecordType& t = PackRecord(type);
        if (!visited.insert(((uint64_t)type << 32) | off).second)
            return;
        char buf[160];
        if ((uint64_t)off + t.fileSize > size) {
            snprintf(buf, sizeof buf, "%s at 0x%X: outside the data (0x%X bytes)", t.name, off, size);
            Error(buf);
            return;
        }
        r.records++;
        r.recordsByType[t.name]++;
        // PMR_CENSUS_LIST=<record type name>: print "<entry> 0x<offset>" of every such record (for looking at them);
        // PMR_CENSUS_LIST=* prints every record, with its type name after the offset.
        static const char* list = getenv("PMR_CENSUS_LIST");
        if (list && !strcmp(list, t.name))
            printf("LIST %s 0x%X\n", r.name.c_str(), off);
        else if (list && !strcmp(list, "*"))
            printf("LIST %s 0x%X %s\n", r.name.c_str(), off, t.name);
        extents[off] = {off + t.fileSize, type};
        for (int i = 0; i < t.fieldCount; i++) {
            const PackField& f = t.fields[i];
            if (!IsPointer(f.kind))
                continue;
            uint32_t slot = off + f.fileOffset;
            uint32_t v = Word(slot);
            auto it = slots.find(slot);
            if (it == slots.end()) {
                // An untyped (Opaque) member may hold a plain value where it is not relocated (pointer-or-value: a
                // texture handle, a code value); the translator keeps it as it is.
                if (v != 0 && f.kind != FieldKind::Opaque && !(f.valueElements && f.kind == FieldKind::Ptr)) {
                    snprintf(buf, sizeof buf, "%s at 0x%X: %s = 0x%X is not relocated", t.name, off, f.name, v);
                    Error(buf);
                }
                continue;
            }
            covered[slot] = type;
            if (it->second)
                continue;   // a word of another pack
            uint32_t n = Count(type, off, f.countOffset);
            int target = FieldTarget(f, d, size, off, v);
            FieldKind fk = (f.kind == FieldKind::Ptr || f.kind == FieldKind::PtrArray) && target < 0 ? FieldKind::Opaque
                                                                                                       : f.kind;
            switch (fk) {
            case FieldKind::Ptr:
                if (f.countOffset >= 0)
                    passed[((uint64_t)target << 32) | v] = n;
                Push(target, v);
                break;
            case FieldKind::PtrArray:
                for (uint32_t k = 0; k < n; k++)
                    Push(target, v + k * PackRecord(target).fileSize);
                break;
            case FieldKind::PtrPtrArray:
                extents[v] = {v + 4 * n, -1};
                for (uint32_t k = 0; k < n; k++) {
                    uint32_t ps = v + 4 * k, pv = Word(ps);
                    auto pt = slots.find(ps);
                    if (pt == slots.end()) {
                        if (pv != 0 && !f.valueElements) {
                            snprintf(buf, sizeof buf, "%s at 0x%X: %s[%u] = 0x%X is not relocated", t.name, off, f.name,
                                     k, pv);
                            Error(buf);
                        }
                        continue;
                    }
                    int et = FieldTarget(f, d, size, off, pv);
                    covered[ps] = et >= 0 ? et : type;
                    if (pt->second)
                        continue;
                    if (et >= 0)
                        Push(et, pv);
                    else
                        opaque.push_back({pv, std::string(t.name) + "::" + f.name + "[]"});
                }
                break;
            case FieldKind::Opaque:
                if (type == kRec_Script) {
                    snprintf(buf, sizeof buf, "[%s] %s::%s", kind.c_str(), t.name, f.name);
                    opaque.push_back({v, buf});
                } else
                    opaque.push_back({v, std::string(t.name) + "::" + f.name});
                break;
            default:
                break;
            }
        }
    }

    void Drain()
    {
        while (!queue.empty()) {
            Item it = queue.front();
            queue.pop_front();
            Visit(it.type, it.off);
        }
    }

    // A typed extent containing o (record or pointer array), or extents.end().
    std::map<uint32_t, std::pair<uint32_t, int>>::const_iterator Containing(uint32_t o) const
    {
        auto it = extents.upper_bound(o);
        if (it == extents.begin())
            return extents.end();
        --it;
        return o < it->second.first ? it : extents.end();
    }

    void Run()
    {
        for (uint32_t o : e.relocs)
            slots[o] = false;
        for (const content::PackFixup& f : e.ptrFixups) {
            bool cross = (f.ref & 0xFFFF0000u) != 0;
            if (cross)
                r.crossSlots++;
            slots[f.offset] = cross;
        }
        r.slots = slots.size();

        // Roots from the entry header.
        uint32_t texCount = e.H(5), texTable = e.H(6), resCount = e.H(12), res = e.H(15);
        for (uint32_t i = 0; i < texCount; i++)
            Push(kRec_TexHeader, texTable + i * 0x40);
        for (uint32_t i = 0; i < resCount; i++)
            Push(kRec_ShaderRef, res + i * 0xC);
        // The data section's root: a script table {count, entries} or an untyped record (a course's level).
        // Its type: the rule table (PackRoots.cpp), else a script table or a level by its shape.
        const PackRootRule* rule = size ? FindRootRule(packKind, e.group) : nullptr;
        int root = rule ? rule->rootType : IsScriptTableRoot(e) ? (int)kRec_ScriptTable : CourseRootRecord(e);
        if (root >= 0)
            Push(root, 0);
        else if (size)
            opaque.push_back({0, "[" + kind + "] (root) data + 0"});
        Drain();
        // Models: the records reach them; the signature scan finds the ones no typed record reaches yet.
        for (uint32_t o : ScanModelRecords(e)) {
            r.models++;
            if (visited.count(((uint64_t)kRec_ShapeHeader << 32) | o))
                r.modelsByRecords++;
            else {
                // PMR_CENSUS_LIST=+models: the models only the signature scan finds.
                static const char* list = getenv("PMR_CENSUS_LIST");
                if (list && !strcmp(list, "+models"))
                    printf("SCANNED %s 0x%X\n", r.name.c_str(), o);
                Push(kRec_ShapeHeader, o);
            }
        }
        Drain();

        r.covered = covered.size();
        for (auto& c : covered)
            r.coveredByType[PackRecord(c.second).name]++;

        // Untyped objects: a relocation target starts one; a slot belongs to the object starting at or before it.
        std::vector<uint32_t> starts;
        starts.push_back(0);
        for (auto& s : slots)
            if (!s.second)
                starts.push_back(Word(s.first));
        for (auto& x : extents)
            starts.push_back(x.first);
        for (auto& o : opaque)
            starts.push_back(o.first);
        std::sort(starts.begin(), starts.end());
        starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
        auto objOf = [&](uint32_t o) { return *(std::upper_bound(starts.begin(), starts.end(), o) - 1); };

        std::unordered_map<uint32_t, std::vector<uint32_t>> objSlots;   // untyped object -> its unknown slots
        for (auto& s : slots) {
            if (covered.count(s.first))
                continue;
            auto c = Containing(s.first);
            if (c != extents.end()) {
                char buf[96];
                int ty = c->second.second;
                snprintf(buf, sizeof buf, "missing member: %s + 0x%X", ty >= 0 ? PackRecord(ty).name : "pointer array",
                         s.first - c->first);
                CensusGroup& g = r.unknown[buf];
                g.slots++;
                r.missingMember++;
                continue;
            }
            objSlots[objOf(s.first)].push_back(s.first);
        }
        // Each root's own slots count under its label; each object a root's slot points to starts a group
        // "label > +0xNN" (the member of the root it hangs from), which its descendants inherit.
        std::unordered_map<uint32_t, std::string> label;
        for (auto& root : opaque) {
            if (Containing(root.first) != extents.end())
                continue;
            uint32_t o0 = objOf(root.first);
            if (label.count(o0))
                continue;
            label[o0] = root.second + " (own)";
            std::deque<uint32_t> q;
            auto it0 = objSlots.find(o0);
            if (it0 != objSlots.end()) {
                for (uint32_t s : it0->second) {
                    uint32_t t = Word(s);
                    if (slots[s] || Containing(t) != extents.end())
                        continue;
                    char buf[32];
                    snprintf(buf, sizeof buf, " > +0x%X", s - o0);
                    if (label.emplace(objOf(t), root.second + buf).second)
                        q.push_back(objOf(t));
                }
            }
            while (!q.empty()) {
                uint32_t o = q.front();
                q.pop_front();
                auto it = objSlots.find(o);
                if (it == objSlots.end())
                    continue;
                const std::string l = label[o];
                for (uint32_t s : it->second) {
                    if (slots[s])
                        continue;
                    uint32_t t = Word(s);
                    if (Containing(t) != extents.end())
                        continue;
                    uint32_t to = objOf(t);
                    if (label.emplace(to, l).second)
                        q.push_back(to);
                }
            }
        }
        std::unordered_map<const CensusGroup*, uint32_t> exampleOff;
        for (auto& os : objSlots) {
            auto l = label.find(os.first);
            // PMR_CENSUS_LIST=+unreached: the objects (and their slots) no typed record or root reaches.
            static const char* listU = getenv("PMR_CENSUS_LIST");
            if (l == label.end() && listU && !strcmp(listU, "+unreached"))
                for (uint32_t s : os.second)
                    printf("UNREACHED %s 0x%X slot 0x%X\n", r.name.c_str(), os.first, s);
            CensusGroup& g = r.unknown[l == label.end() ? std::string("(unreached)") : l->second];
            g.slots += os.second.size();
            g.objects++;
            if (g.example.empty() || os.first < exampleOff[&g]) {
                char ex[64];
                snprintf(ex, sizeof ex, " @0x%X", os.first);
                g.example = r.name + ex;
                exampleOff[&g] = os.first;
            }
        }

        // The other tables against the typed records.
        auto inTyped = [&](uint32_t o) { auto c = Containing(o); return c != extents.end() && c->second.second >= 0; };
        for (const content::PackFixup& f : e.texFixups) {
            r.texFixups++;
            if (inTyped(f.offset) || InAnimFrames(f.offset))
                r.texFixupsTyped++;
        }
        for (const content::PackFixup& f : e.handleFixups) {
            r.sndFixups++;
            if (inTyped(f.offset))
                r.sndFixupsTyped++;
        }
        for (const content::PackFixup& l : e.links) {
            r.links++;
            if (l.offset >= 0x18 && visited.count(((uint64_t)kRec_ShapePrim << 32) | (l.offset - 0x18)))
                r.linksTyped++;
        }
        uint32_t sndCount = e.H(8), sndDescs = e.H(9);
        std::unordered_set<uint32_t> descs;
        for (uint32_t i = 0; i < sndCount; i++)
            descs.insert(sndDescs + i * 0x20);
        for (uint32_t o : e.soundRelocs) {
            r.soundRelocs++;
            if (descs.count(o))
                r.soundRelocsTyped++;
        }
    }

    // Texture-fixup targets inside a ShaderAnim's frame list (a blob of handles).
    std::vector<std::pair<uint32_t, uint32_t>> frameLists;
    bool InAnimFrames(uint32_t o)
    {
        if (frameLists.empty()) {
            for (auto& x : extents) {
                if (x.second.second != kRec_ShaderAnim)
                    continue;
                uint32_t n = Word(x.first), p = Word(x.first + 4);
                frameLists.push_back({p, p + 4 * n});
            }
            frameLists.push_back({~0u, ~0u});
        }
        for (auto& fl : frameLists)
            if (o >= fl.first && o < fl.second)
                return true;
        return false;
    }
};

std::string Num(uint64_t v)
{
    std::string s = std::to_string(v);
    for (int i = (int)s.size() - 3; i > 0; i -= 3)
        s.insert((size_t)i, ",");
    return s;
}

} // namespace

std::string PackKind(const std::string& fileName)
{
    std::string b = fileName.substr(0, fileName.find('.'));
    std::string l = b;
    for (char& c : l)
        c = (char)tolower((unsigned char)c);
    // "_l2": the Clockbuster versions of the courses (converted PSP packs).
    if (l.size() == 5 && (l.substr(2) == "_l1" || l.substr(2) == "_l2"))
        return "course";
    if (l.size() == 3 && l[2] == 'a' && l != "mcp")
        return "arena";
    return b;
}

CensusResult RunCensus(const PackFile::Entry& e, const std::string& name, const std::string& kind)
{
    CensusResult r;
    r.name = name;
    if (e.opaque)
        return r;
    char g[48];
    snprintf(g, sizeof g, "%s %u", kind.c_str(), e.group);
    Walker w(e, r, g, kind);
    w.Run();
    return r;
}

std::string CensusSummaryLine(const CensusResult& r)
{
    char buf[512];
    double pct = r.slots ? 100.0 * (double)r.covered / (double)r.slots : 100.0;
    snprintf(buf, sizeof buf,
             "%-22s slots %9s (cross %s)  covered %9s %5.1f %%  records %s  errors %s  texfix %s/%s  links %s/%s  "
             "sndrel %s/%s  models by records %s/%s",
             r.name.c_str(), Num(r.slots).c_str(), Num(r.crossSlots).c_str(), Num(r.covered).c_str(), pct,
             Num(r.records).c_str(), Num(r.errors).c_str(), Num(r.texFixupsTyped).c_str(), Num(r.texFixups).c_str(),
             Num(r.linksTyped).c_str(), Num(r.links).c_str(), Num(r.soundRelocsTyped).c_str(),
             Num(r.soundRelocs).c_str(), Num(r.modelsByRecords).c_str(), Num(r.models).c_str());
    return buf;
}

} } }
