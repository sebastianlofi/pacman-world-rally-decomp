// pmr_pack_load: every entry of the player's own PC packs through the 64-bit loader (PackLoader.h), as the game
// does it: LoadDataPack (the reads of DataPack_Base::LoadDataPack from the file at the entry), Initialize (textures,
// texture / sound-handle fixups, shaders, shader links), the shared packs a slot names opened on first use (gShared
// group 8, Kart group 8), UnInitialize. Then checks:
//  - the translation (PackTranslator::Verify: every typed record field by field against the file, models' meshes);
//  - the root: a typed root is the translated record at data + 0; an untyped root's pointer table entries are the
//    native records its relocated words point to (models: version, LOD count and name as in the file);
//  - cross-pack pointer fixups: the other pack's root word, a native model whose name is the file's;
//  - every texture / sound-handle fixup placed, and holding the handle the fake services gave;
//  - shader links on typed meshes get the native Gfx::DrawCmd; sound relocations on descriptors.
//
//   pmr_pack_load [-v] <PC folder | pack.xpc>...
//
// Game data is read only; nothing is written.
#include "port/PackLoader.h"
#include "port/PackSchema.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "pmr/DataPack.h"
#include "pmr/PackRecords.h"

using namespace pmr::enh;
using namespace pmr::enh::port;

namespace {

struct File
{
    std::string path, name;     // name: "Intrface"
    content::Bytes bytes;
    struct Dir { uint32_t type, group, id, c, size, offset; };
    std::vector<Dir> dir;
    bool Open(const std::string& p)
    {
        path = p;
        name = std::filesystem::path(p).stem().string();
        if (!content::ReadFileBytes(p, bytes) || bytes.size() < 0x10)
            return false;
        uint32_t n = content::Le32(bytes.data() + 0xC);
        if (content::Le32(bytes.data()) != 0x20100A0 || 0x10 + 0x18ull * n > bytes.size())
            return false;
        for (uint32_t i = 0; i < n; i++) {
            const uint8_t* d = bytes.data() + 0x10 + 0x18 * i;
            dir.push_back({content::Le32(d), content::Le32(d + 4), content::Le32(d + 8), content::Le32(d + 12),
                           content::Le32(d + 16), content::Le32(d + 20)});
        }
        return true;
    }
    uint32_t EntryPos(const Dir& d) const { return 0x10 + 0x18 * (uint32_t)dir.size() + d.offset; }
};

struct Stream : PackStream
{
    const content::Bytes& b;
    size_t pos;
    Stream(const content::Bytes& bytes, size_t p) : b(bytes), pos(p) {}
    bool Read(void* dst, uint32_t n) override
    {
        size_t k = pos < b.size() ? std::min<size_t>(n, b.size() - pos) : 0;
        memcpy(dst, b.data() + pos, k);
        memset((uint8_t*)dst + k, 0, n - k);
        pos += n;
        return k == n;
    }
};

struct Loader;

// Handles: textures 0x1000 * pack number + index + 1, sounds 0x2000 * ... (u16, distinct per pack), shaders
// counted. A cross-pack fixup gets the other pack's handle.
struct FakeServices : PackServices
{
    Loader& L;
    uint16_t texBase = 0, sndBase = 0, texNext = 0, sndNext = 0, shaders = 0;
    std::vector<std::pair<void*, uint32_t>> shapes;
    uint64_t freedBlocks = 0, logs = 0;
    explicit FakeServices(Loader& l) : L(l) {}
    void* Alloc(size_t n) override { return new uint8_t[n]; }
    void* AllocSound(size_t n, char*) override { return new uint8_t[n]; }
    void FreeBlock(void* p) override { delete[] (uint8_t*)p; freedBlocks++; }
    uint16_t LoadTexture(const Gfx::TexHeader&) override { return (uint16_t)(texBase + ++texNext); }
    void UnloadTexture(uint16_t) override {}
    uint16_t LoadSound(DataPackSound*) override { return (uint16_t)(sndBase + ++sndNext); }
    void Log(const char*) override { logs++; }
    uint16_t AddShader(ShaderDef*) override { return ++shaders; }
    void ReleaseShader(ShaderDef*) override {}
    void AddShape(void* key, uint32_t res) override { shapes.push_back({key, res}); }
    void Unlink(void*) override {}
    DataPack* OpenShared(DataPackSlot* slot, uint32_t id) override;
};

struct Loaded
{
    File* file = nullptr;
    const File::Dir* dir = nullptr;
    std::unique_ptr<DataPack> pack;
    std::unique_ptr<FakeServices> sv;
    DataPackHeader h;
};

struct Loader
{
    std::string folder;
    std::map<std::string, std::unique_ptr<File>> files;     // by lower-case name
    std::vector<std::unique_ptr<Loaded>> shared;            // opened through slots
    uint16_t packNo = 0;
    bool verbose = false;

    File* GetFile(const std::string& name)
    {
        std::string l = name;
        std::transform(l.begin(), l.end(), l.begin(), ::tolower);
        auto it = files.find(l);
        if (it != files.end())
            return it->second.get();
        for (auto& de : std::filesystem::directory_iterator(folder)) {
            std::string s = de.path().stem().string(), ext = de.path().extension().string();
            std::transform(s.begin(), s.end(), s.begin(), ::tolower);
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (s == l && ext == ".xpc") {
                std::unique_ptr<File> f(new File);
                if (!f->Open(de.path().string()))
                    return nullptr;
                return (files[l] = std::move(f)).get();
            }
        }
        return nullptr;
    }

    std::unique_ptr<Loaded> Load(File* f, const File::Dir& d)
    {
        std::unique_ptr<Loaded> L(new Loaded);
        L->file = f;
        L->dir = &d;
        L->pack.reset(new DataPack);
        L->sv.reset(new FakeServices(*this));
        packNo++;
        L->sv->texBase = (uint16_t)(packNo * 0x400);
        L->sv->sndBase = (uint16_t)(packNo * 0x400 + 0x200);
        Stream in(f->bytes, f->EntryPos(d));
        LoadDataPack64(in, L->pack.get(), 1, *L->sv, &L->h, f->name, d.group);
        Initialize64(L->pack.get(), *L->sv);
        return L;
    }

    // The shared-resource extractor: the slot's pack file, its group-8 entry (gShared 8/1, Kart 8/2).
    DataPack* OpenShared(const char* name)
    {
        for (auto& s : shared)
            if (s->file->name == name)
                return s->pack.get();
        File* f = GetFile(name);
        if (!f)
            return nullptr;
        for (const File::Dir& d : f->dir)
            if (d.group == 8) {
                shared.push_back(Load(f, d));
                return shared.back()->pack.get();
            }
        return nullptr;
    }
};

DataPack* FakeServices::OpenShared(DataPackSlot* slot, uint32_t)
{
    char name[13] = {};
    memcpy(name, slot->m_name, 12);
    return L.OpenShared(name);
}

std::string Num(uint64_t v)
{
    std::string s = std::to_string(v);
    for (int i = (int)s.size() - 3; i > 0; i -= 3)
        s.insert((size_t)i, ",");
    return s;
}

struct Totals
{
    uint64_t entries = 0, records = 0, fields = 0, mismatches = 0, models = 0, meshes = 0;
    uint64_t typedRoots = 0, rootTables = 0, rootWords = 0, cross = 0, crossChecked = 0;
    uint64_t texFix = 0, sndFix = 0, unplaced = 0, links = 0, linksTyped = 0, sndRel = 0, sndRelPlaced = 0;
    uint64_t handleChecks = 0;
};

// A native model against the file's record at `off` of `lp`'s data.
bool SameModel(const LoadedPack& lp, const void* n, uint32_t off)
{
    const auto* h = (const sbi::Shape::Header*)n;
    const uint8_t* d = lp.entry.data.data();
    if (!h || (size_t)off + 0x40 > lp.entry.data.size())
        return false;
    uint32_t nm = content::Le32(d + off + 8);
    return h->m_version == content::Le16(d + off) && h->m_lodCount == content::Le16(d + off + 2) && h->m_name &&
           nm < lp.entry.data.size() && strcmp(h->m_name, (const char*)d + nm) == 0;
}

void Miss(Totals& t, const std::string& where, const std::string& what)
{
    t.mismatches++;
    if (t.mismatches <= 20)
        printf("    MISMATCH %s: %s\n", where.c_str(), what.c_str());
}

void Check(Loader& ld, Loaded& L, Totals& t)
{
    DataPack* p = L.pack.get();
    LoadedPack* lp = LoadedPackOf(p);
    char where[96];
    snprintf(where, sizeof where, "%s %u/%u", L.file->name.c_str(), L.dir->group, L.dir->id);
    t.entries++;
    if (!lp) {
        Miss(t, where, "not loaded");
        return;
    }
    TranslateStats st;
    lp->tr->Verify(st);
    t.records += st.records;
    t.fields += st.fields;
    t.models += st.models;
    t.meshes += st.meshes;
    t.mismatches += st.mismatches;
    for (size_t i = 0; i < st.samples.size() && i < 5; i++)
        printf("    MISMATCH %s: %s\n", where, st.samples[i].c_str());
    const content::PackFile::Entry& e = lp->entry;
    const uint8_t* d = e.data.data();
    // The root.
    if (lp->rootType >= 0) {
        t.typedRoots++;
        if ((void*)p->m_base != lp->tr->Get(lp->rootType, 0))
            Miss(t, where, "m_base is not the typed root");
    } else if (!lp->rootTable.empty()) {
        t.rootTables++;
        if ((void*)p->m_base != (void*)lp->rootTable.data())
            Miss(t, where, "m_base is not the root table");
        for (size_t k = 0; k < lp->rootTable.size(); k++) {
            t.rootWords++;
            uint32_t w = content::Le32(d + 4 * k);
            bool model = std::binary_search(lp->models.begin(), lp->models.end(), w);
            if (!lp->rootTable[k] || (model && !SameModel(*lp, lp->rootTable[k], w)))
                Miss(t, where, "root word " + std::to_string(k) + " does not map to its record");
        }
    } else if ((const uint8_t*)p->m_base != lp->tr->Data() && !e.data.empty())
        Miss(t, where, "untyped root is not the data");
    // Cross-pack pointer fixups: the other pack's root word.
    for (const content::PackFixup& f : e.ptrFixups) {
        if (!(f.ref & 0xFFFF0000u))
            continue;
        t.cross++;
        uint32_t id = f.ref >> 16, idx = f.ref & 0xFFFF;
        int k = p->m_slots.m_s[0].m_id != id;
        DataPack* o = p->m_slots.m_s[k].m_pack ? p->m_slots.m_s[k].m_pack : ld.OpenShared(p->m_slots.m_s[k].m_name);
        LoadedPack* olp = o ? LoadedPackOf(o) : nullptr;
        void* n = o ? OtherRootWord(o, idx, -1) : nullptr;
        if (!olp || !n || (size_t)4 * idx + 4 > olp->entry.data.size()) {
            Miss(t, where, "cross-pack fixup at 0x" + std::to_string(f.offset) + " unresolved");
            continue;
        }
        uint32_t w = content::Le32(olp->entry.data.data() + 4 * idx);
        if (std::binary_search(olp->models.begin(), olp->models.end(), w) && !SameModel(*olp, n, w))
            Miss(t, where, "cross-pack fixup resolves to the wrong model");
        else
            t.crossChecked++;
    }
    // Handle fixups: placed, and the native slot holds the handle.
    auto handles = [&](const std::vector<content::PackFixup>& fx, bool snd) {
        for (const content::PackFixup& f : fx) {
            uint32_t want = 0;
            if (f.ref & 0xFFFF0000u) {
                int k = p->m_slots.m_s[0].m_id != (f.ref >> 16);
                DataPack* o = p->m_slots.m_s[k].m_pack;
                want = o ? (snd ? o->m_sounds : o->m_tex)[f.ref & 0xFFFF] : 0;
            } else
                want = (snd ? p->m_sounds : p->m_tex)[f.ref];
            const uint8_t* n = (const uint8_t*)lp->tr->NativeAt(f.offset);
            uint32_t have;
            if (!n)
                continue;   // counted as unplaced by the loader
            memcpy(&have, n, 4);
            t.handleChecks++;
            if (have != want || want == 0)
                Miss(t, where, std::string(snd ? "sound" : "texture") + " fixup at 0x" + std::to_string(f.offset) +
                                   " holds the wrong handle");
        }
    };
    handles(e.texFixups, false);
    handles(e.handleFixups, true);
    t.texFix += e.texFixups.size();
    t.sndFix += e.handleFixups.size();
    t.unplaced += lp->unplacedFixups;
    if (lp->unplacedFixups)
        Miss(t, where, Num(lp->unplacedFixups) + " fixups on no scalar member");
    // Shader links.
    for (size_t i = 0; i < L.sv->shapes.size() && i < e.links.size(); i++) {
        t.links++;
        void* key = L.sv->shapes[i].first;
        uint32_t prim = e.links[i].offset - 0x18;
        void* mesh = lp->tr->NativeAt(prim + 0x38);     // m_vertexCount: inside a typed mesh when it is one
        if (!key)
            Miss(t, where, "shader link without a key");
        else if (mesh && mesh != (void*)(lp->tr->Data() + prim + 0x38)) {
            t.linksTyped++;
            const auto* pr = (const sbi::Shape::Prim*)((uint8_t*)mesh - offsetof(sbi::Shape::Prim, m_vertexCount));
            if (key != (void*)&pr->m_cmd)
                Miss(t, where, "shader link key is not the mesh's Gfx::DrawCmd");
        }
        if (L.sv->shapes[i].second != p->m_resIds[e.links[i].ref])
            Miss(t, where, "shader link with the wrong shader id");
    }
    t.sndRel += lp->soundRelocs.size();
    t.sndRelPlaced += lp->soundRelocsPlaced;
    if (lp->soundRelocsPlaced != lp->soundRelocs.size())
        Miss(t, where, "sound relocation on no descriptor");
    if (ld.verbose)
        printf("  %-22s records %8s  root %s%s  cross %s  texfix %s  sndfix %s  links %s\n", where,
               Num(st.records).c_str(), lp->rootType >= 0 ? PackRecord(lp->rootType).name : "untyped",
               lp->rootTable.empty() ? "" : (" (table of " + std::to_string(lp->rootTable.size()) + ")").c_str(),
               Num(lp->crossSlots).c_str(), Num(e.texFixups.size()).c_str(), Num(e.handleFixups.size()).c_str(),
               Num(e.links.size()).c_str());
}

void Release(Loaded& L)
{
    UnInitialize64(L.pack.get(), *L.sv);
    ReleaseLoadedPack(L.pack.get());
    delete[] (uint8_t*)L.pack->m_sounds;
    delete[] (uint8_t*)L.pack->m_sndBlock;
}

} // namespace

int main(int argc, char** argv)
{
    Loader ld;
    std::vector<std::string> paths;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v"))
            ld.verbose = true;
        else
            paths.push_back(argv[i]);
    }
    if (paths.empty()) {
        fprintf(stderr, "usage: pmr_pack_load [-v] <PC folder | pack.xpc>...\n");
        return 2;
    }
    std::vector<std::string> files;
    for (const std::string& a : paths) {
        if (std::filesystem::is_directory(a)) {
            ld.folder = a;
            for (auto& de : std::filesystem::directory_iterator(a)) {
                std::string ext = de.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext == ".xpc")
                    files.push_back(de.path().string());
            }
        } else {
            files.push_back(a);
            ld.folder = std::filesystem::path(a).parent_path().string();
        }
    }
    std::sort(files.begin(), files.end());
    Totals t;
    uint64_t packs = 0;
    for (const std::string& path : files) {
        File* f = ld.GetFile(std::filesystem::path(path).stem().string());
        if (!f) {
            printf("%s: cannot read\n", path.c_str());
            t.mismatches++;
            continue;
        }
        packs++;
        for (const File::Dir& d : f->dir) {
            std::unique_ptr<Loaded> L = ld.Load(f, d);
            Check(ld, *L, t);
            Release(*L);
        }
    }
    for (auto& s : ld.shared)
        Check(ld, *s, t);
    printf("pmr_pack_load (pointer size %zu): %s packs, %s entries (+ %zu shared opened through slots)\n", sizeof(void*),
           Num(packs).c_str(), Num(t.entries - ld.shared.size()).c_str(), ld.shared.size());
    printf("  translated records %s, fields %s, models %s, meshes %s\n", Num(t.records).c_str(), Num(t.fields).c_str(),
           Num(t.models).c_str(), Num(t.meshes).c_str());
    printf("  roots: typed %s, pointer tables %s (%s words), cross-pack fixups %s / %s resolved to the other pack's "
           "root word\n", Num(t.typedRoots).c_str(), Num(t.rootTables).c_str(), Num(t.rootWords).c_str(),
           Num(t.crossChecked).c_str(), Num(t.cross).c_str());
    printf("  texture fixups %s, sound-handle fixups %s, handles checked %s, unplaced %s; shader links %s (%s on typed "
           "meshes); sound relocations %s / %s on descriptors\n", Num(t.texFix).c_str(), Num(t.sndFix).c_str(),
           Num(t.handleChecks).c_str(), Num(t.unplaced).c_str(), Num(t.links).c_str(), Num(t.linksTyped).c_str(),
           Num(t.sndRelPlaced).c_str(), Num(t.sndRel).c_str());
    printf("  mismatches %s\n", Num(t.mismatches).c_str());
    for (auto& s : ld.shared)
        Release(*s);
    return t.mismatches ? 1 : 0;
}
