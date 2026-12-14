#include "port/PackLoader.h"

#include "port/PackRoots.h"
#include "port/PackSchema.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "pmr/DataPack.h"
#include "pmr/PackRecords.h"

namespace pmr { namespace enh { namespace port {

using content::PackFile;
using content::PackFixup;

namespace {

static_assert(sizeof(PackFixup) == 8 && sizeof(DataPackFixup) == 8 && sizeof(DataPackLink) == 8,
              "the fixup / link tables are handed to DataPack as they are read");

std::mutex g_lock;
std::unordered_map<const DataPack*, std::unique_ptr<LoadedPack>>& Packs()
{
    static std::unordered_map<const DataPack*, std::unique_ptr<LoadedPack>> m;
    return m;
}

uint32_t Pad32(uint32_t n) { return (n & 0x1F) == 0 ? 0 : 0x20 - (n & 0x1F); }
uintptr_t AlignUp(uintptr_t v, int shift)
{
    uintptr_t a = (uintptr_t)1 << shift;
    return (v + a - 1) & ~(a - 1);
}

std::vector<PackFixup> Table(const uint8_t* p, uint32_t n)
{
    std::vector<PackFixup> v(n);
    for (uint32_t i = 0; i < n; i++)
        v[i] = {content::Le32(p + 8 * i), content::Le32(p + 8 * i + 4)};
    return v;
}

// The cross-pack hook in PackTranslator (SetCrossResolver(fn(packId, index, recordType)) / RootTarget(index,
// recordType)), used when the translator has it.
template <class T, class F>
auto SetResolver(T& t, F&& f, int) -> decltype(t.SetCrossResolver(std::function<void*(uint32_t, uint32_t, int)>(f)),
                                                bool())
{
    t.SetCrossResolver(std::function<void*(uint32_t, uint32_t, int)>(f));
    return true;
}
template <class T, class F>
bool SetResolver(T&, F&&, long) { return false; }

template <class T>
auto TranslatorRootTarget(T& t, uint32_t index, int type, int) -> decltype((void*)t.RootTarget(index, type))
{
    return t.RootTarget(index, type);
}
template <class T>
void* TranslatorRootTarget(T&, uint32_t, int, long) { return (void*)-1; }

bool IsRelocated(const PackFile::Entry& e, uint32_t off)
{
    if (std::binary_search(e.relocs.begin(), e.relocs.end(), off))
        return true;
    for (const PackFixup& f : e.ptrFixups)
        if (f.offset == off && !(f.ref & 0xFFFF0000u))
            return true;
    return false;
}

// Word `index` of a translated entry's data as the native pointer its translation made: the typed record the
// relocated word points to (of `type`, translated on demand; any type when -1: a model, a record whose first member
// is a scalar), else the data block's byte.
void* RootWord(const PackFile::Entry& e, PackTranslator& tr, const std::vector<uint32_t>& models, uint32_t index,
               int type)
{
    void* viaTr = TranslatorRootTarget(tr, index, type, 0);
    if (viaTr != (void*)-1)
        return viaTr;
    uint32_t slot = 4 * index;
    if ((size_t)slot + 4 > e.data.size())
        return nullptr;
    uint32_t w = content::Le32(e.data.data() + slot);
    if (!IsRelocated(e, slot))
        return w ? (void*)(uintptr_t)w : nullptr;
    if (type >= 0)
        return tr.Get(type, w);
    if (std::binary_search(models.begin(), models.end(), w))
        return tr.Get(kRec_ShapeHeader, w);
    void* n = tr.NativeAt(w);
    return n ? n : (void*)(tr.Data() + w);
}

// The slot of a pack id (`p->m_slots`: slot 0 when its id matches, else slot 1), with its pack opened on first use.
DataPack* SlotPack(DataPackSlot* slots, uint32_t id, PackServices& sv)
{
    int k = slots[0].m_id != id;
    if (!slots[k].m_pack)
        slots[k].m_pack = sv.OpenShared(&slots[k], id);
    return slots[k].m_pack;
}

uint16_t* HandlesOf(DataPack* p, bool sounds) { return sounds ? p->m_sounds : p->m_tex; }

// The texture or sound-handle fixups of a pack (RefreshTextures / Initialize).
void ApplyHandleFixups(DataPack* p, LoadedPack& lp, const DataPackFixup* fix, uint32_t n, bool sounds, PackServices& sv)
{
    for (uint32_t i = 0; i < n; i++) {
        uint32_t ref = fix[i].m_ref;
        uint32_t v = 0;
        if (ref & 0xFFFF0000u) {
            DataPack* o = SlotPack(p->m_slots.m_s, ref >> 16, sv);
            if (o && HandlesOf(o, sounds))
                v = HandlesOf(o, sounds)[ref & 0xFFFF];
        } else if (HandlesOf(p, sounds))
            v = HandlesOf(p, sounds)[ref];
        if (!lp.tr->PutWord(fix[i].m_offset, v))
            lp.unplacedFixups++;
    }
}

void BuildRoot(DataPack* p, LoadedPack& lp)
{
    PackRoots roots = RootsOf(lp.entry, lp.fileName);
    lp.rootType = roots.dataType;
    lp.models = roots.models;
    std::sort(lp.models.begin(), lp.models.end());
    const std::vector<uint32_t>& models = lp.models;
    const PackFile::Entry& e = lp.entry;
    void* base = nullptr;
    if (lp.rootType >= 0)
        base = lp.tr->Get(lp.rootType, 0);
    if (!base && !e.data.empty()) {
        // Untyped root: a leading run of relocated words (a list of record pointers) becomes a native table.
        uint32_t end = (uint32_t)e.data.size();
        for (uint32_t k = 0; 4 * k + 4 <= end && IsRelocated(e, 4 * k); k++) {
            end = std::min(end, content::Le32(e.data.data() + 4 * k));
            if (4 * k + 4 > end)
                break;
            lp.rootTable.push_back(RootWord(e, *lp.tr, models, k, -1));
        }
        base = lp.rootTable.empty() ? (void*)lp.tr->Data() : (void*)lp.rootTable.data();
    }
    p->m_base = (uintptr_t)base;
}

} // namespace

LoadedPack* LoadedPackOf(const DataPack* p)
{
    std::lock_guard<std::mutex> g(g_lock);
    auto it = Packs().find(p);
    return it == Packs().end() ? nullptr : it->second.get();
}

void ReleaseLoadedPack(const DataPack* p)
{
    std::unique_ptr<LoadedPack> old;
    {
        std::lock_guard<std::mutex> g(g_lock);
        auto it = Packs().find(p);
        if (it == Packs().end())
            return;
        old = std::move(it->second);
        Packs().erase(it);
    }
}

namespace {
bool OwnsLocked(const LoadedPack& lp, const void* addr)
{
    uintptr_t a = (uintptr_t)addr;
    if (!lp.rootTable.empty() && a >= (uintptr_t)lp.rootTable.data()
        && a < (uintptr_t)(lp.rootTable.data() + lp.rootTable.size()))
        return true;
    return lp.tr && lp.tr->Owns(addr);
}
} // namespace

bool PackOwns(const DataPack* p, const void* addr)
{
    std::lock_guard<std::mutex> g(g_lock);
    auto it = Packs().find(p);
    return it != Packs().end() && OwnsLocked(*it->second, addr);
}

int RangeOwns(intptr_t begin, intptr_t end, const void* addr)
{
    std::lock_guard<std::mutex> g(g_lock);
    for (const auto& kv : Packs()) {
        const DataPack* p = kv.first;
        if (!p->m_base || (intptr_t)p->m_base != begin || (intptr_t)(p->m_base + p->m_dataSize) != end)
            continue;
        return OwnsLocked(*kv.second, addr) ? 1 : 0;
    }
    return -1;
}

bool PackFileOffsetOf(const DataPack* p, const void* addr, uint32_t* off)
{
    LoadedPack* lp = LoadedPackOf(p);
    if (!lp)
        return false;
    uintptr_t a = (uintptr_t)addr;
    if (!lp->rootTable.empty() && a >= (uintptr_t)lp->rootTable.data()
        && a < (uintptr_t)(lp->rootTable.data() + lp->rootTable.size())) {
        if ((a - (uintptr_t)lp->rootTable.data()) % sizeof(void*))
            return false;
        *off = (uint32_t)((a - (uintptr_t)lp->rootTable.data()) / sizeof(void*)) * 4;
        return true;
    }
    return lp->tr && lp->tr->FileOffsetOf(addr, off);
}

void* PackAddressAt(const DataPack* p, uint32_t off)
{
    LoadedPack* lp = LoadedPackOf(p);
    if (!lp || !lp->tr)
        return nullptr;
    if (!lp->rootTable.empty() && off % 4 == 0 && off / 4 < lp->rootTable.size())
        return &lp->rootTable[off / 4];     // the root table's word (m_base is the table)
    if (off == 0 && p->m_base)
        return (void*)p->m_base;            // the root record (or the data block)
    return lp->tr->AddressAt(off);
}

void* OtherRootWord(DataPack* p, uint32_t index, int type)
{
    LoadedPack* lp = p ? LoadedPackOf(p) : nullptr;
    if (!lp || !lp->tr)
        return nullptr;
    if (index < lp->rootTable.size() && type < 0)
        return lp->rootTable[index];
    return RootWord(lp->entry, *lp->tr, lp->models, index, type);
}

void LoadDataPack64(PackStream& in, DataPack* p, uint32_t flags, PackServices& sv, DataPackHeader* h,
                    const std::string& fileName, uint32_t group)
{
    ReleaseLoadedPack(p);
    memset((void*)p, 0, sizeof(DataPack));
    DataPackFileEntryHeader fh;
    if (!in.Read(&fh, sizeof fh))
        return;
    // The static header copy (also read by the object-pack reader): the same words, the slots' packs empty.
    h->m_dataSize = fh.m_dataSize; h->m_sndSize = fh.m_sndSize; h->m_sndCount = fh.m_sndCount;
    h->m_relocCount = fh.m_relocCount; h->m_texFixCount = fh.m_texFixCount; h->m_texCount = fh.m_texCount;
    h->m_texDescs = fh.m_texDescs; h->m_sndFixCount = fh.m_sndFixCount; h->m_sndDescCount = fh.m_sndDescCount;
    h->m_sndDescs = fh.m_sndDescs; h->m_28 = fh.m_28; h->m_2c = fh.m_2c; h->m_resCount = fh.m_resCount;
    h->m_linkCount = fh.m_linkCount; h->m_ptrFixCount = fh.m_ptrFixCount; h->m_res = fh.m_res; h->m_40 = fh.m_40;
    h->m_44 = fh.m_44; h->m_bankA = fh.m_bankA; h->m_bankB = fh.m_bankB;
    for (int k = 0; k < 2; k++) {
        memcpy(h->m_slots.m_s[k].m_name, fh.m_slots[k].m_name, sizeof h->m_slots.m_s[k].m_name);
        h->m_slots.m_s[k].m_id = fh.m_slots[k].m_id;
        h->m_slots.m_s[k].m_pack = nullptr;
    }
    p->m_texFixCount = h->m_texFixCount;
    p->m_sndFixCount = h->m_sndFixCount;
    p->m_texCount = h->m_texCount;
    p->m_sndCount = h->m_sndDescCount;
    p->m_14 = h->m_28;
    p->m_resCount = h->m_resCount;
    p->m_linkCount = h->m_linkCount;
    p->m_54 = h->m_40;
    p->m_bankLoaded = 0;
    p->m_dataSize = h->m_dataSize;
    p->m_slots = h->m_slots;

    // The handle block: sound ids, texture handles, shader ids (the original's block also holds the data).
    size_t idBytes = (size_t)p->m_sndCount * 2;
    size_t ids = idBytes + ((size_t)p->m_texCount + p->m_resCount) * 2;
    uint8_t* mem = (uint8_t*)sv.Alloc(ids ? ids : 2);
    if (!mem)
        return;
    memset(mem, 0, ids ? ids : 2);
    p->m_sounds = (u16*)mem;

    std::unique_ptr<LoadedPack> lp(new LoadedPack);
    lp->fileName = fileName;
    lp->group = group;
    PackFile::Entry& e = lp->entry;
    e.group = group;
    e.header.assign((const uint32_t*)&fh, (const uint32_t*)&fh + 0x1E);

    if (h->m_sndSize > 0) {
        uint32_t total = h->m_sndCount * 4;
        char status = 0;
        total += h->m_sndSize + Pad32(total);
        p->m_sndBlock = sv.AllocSound((size_t)total + 0x60, &status);
        if (!p->m_sndBlock) {
            p->m_sounds = nullptr;
            sv.FreeBlock(mem);
            return;
        }
        uint8_t* data = (uint8_t*)AlignUp((uintptr_t)p->m_sndBlock, 6);
        in.Read(data, total);
        p->m_sndData = AlignUp((uintptr_t)data + (uintptr_t)h->m_sndCount * 4, 5);
        uint8_t* snd = (uint8_t*)p->m_sndData;
        lp->soundRelocs.resize(h->m_sndCount);
        for (uint32_t i = 0; i < h->m_sndCount; i++)
            lp->soundRelocs[i] = content::Le32(data + 4 * i);
        std::unordered_set<uint32_t> srel(lp->soundRelocs.begin(), lp->soundRelocs.end());
        // UpdatePointers on the sound data relocates the descriptors' sample pointers: native descriptors here.
        uint32_t n = p->m_sndCount;
        lp->soundDescs.reset(new uint8_t[sizeof(DataPackSound) * (n ? n : 1)]());
        DataPackSound* d = (DataPackSound*)lp->soundDescs.get();
        for (uint32_t i = 0; i < n; i++) {
            uint32_t o = h->m_sndDescs + 0x20 * i;
            if ((uint64_t)o + 0x20 > h->m_sndSize)
                break;
            const uint8_t* f = snd + o;
            uint32_t w = content::Le32(f);
            d[i].m_samples = srel.count(o) ? (void*)(snd + w) : (void*)(uintptr_t)w;
            lp->soundRelocsPlaced += srel.count(o);
            d[i].m_size = content::Le32(f + 4);
            d[i].m_loop = (s32)content::Le32(f + 8);
            d[i].m_rate = content::Le32(f + 0xC);
            d[i].m_10 = content::Le32(f + 0x10);
            d[i].m_volume = content::Le16(f + 0x14);
            d[i].m_16 = content::Le16(f + 0x16);
            d[i].m_18 = content::Le32(f + 0x18);
            d[i].m_1c = content::Le32(f + 0x1C);
        }
        p->m_sndDescs = (uintptr_t)d;
        if (h->m_bankA || (h->m_sndSize > 0 && h->m_sndFixCount == 0))
            p->m_bankA = p->m_sndData + h->m_bankA;
        if (h->m_bankB)
            p->m_bankB = p->m_sndData + h->m_bankB;
        p->m_sndSize = h->m_sndSize;
        if (p->m_bankA && p->m_bankB && (flags & 1)) {
            sv.LoadBank(p->m_bankA, p->m_bankB);
            p->m_bankLoaded = 1;
        }
        for (uint32_t i = 0; i < n; i++) {
            p->m_sounds[i] = (flags & 1) ? sv.LoadSound(&d[i]) : 0;
            if (p->m_sounds[i] == 0 && (flags & 1)) {
                char msg[256];
                snprintf(msg, sizeof msg, "Could not load the SFX, out of sound space.  SFX size = %d\n", (int)d[i].m_size);
                sv.Log(msg);
            }
        }
        if (status) {
            sv.FreeBlock(p->m_sndBlock);
            p->m_sndBlock = nullptr;
            p->m_sndData = 0;
            p->m_sndDescs = 0;
            p->m_bankA = 0;
            p->m_bankB = 0;
        }
    }
    p->m_tex = (u16*)(mem + idBytes);
    p->m_resIds = (u16*)(mem + idBytes + (size_t)p->m_texCount * 2);

    // Tables, data, pointer fixups, relocations: one read, as the original.
    uint32_t tbl = (h->m_linkCount + h->m_sndFixCount + h->m_texFixCount) * 8;
    uint32_t pad = Pad32(tbl);
    size_t fixBytes = ((size_t)h->m_relocCount + (size_t)h->m_ptrFixCount * 2) * 4;
    std::vector<uint8_t> blk((size_t)tbl + pad + h->m_dataSize + fixBytes);
    in.Read(blk.data(), (uint32_t)blk.size());
    const uint8_t* q = blk.data();
    e.texFixups = Table(q, h->m_texFixCount);
    q += 8 * (size_t)h->m_texFixCount;
    e.links = Table(q, h->m_linkCount);
    q += 8 * (size_t)h->m_linkCount;
    e.handleFixups = Table(q, h->m_sndFixCount);
    q += 8 * (size_t)h->m_sndFixCount;
    e.tablePad.assign(q, q + pad);
    q += pad;
    e.data.assign(q, q + h->m_dataSize);
    q += h->m_dataSize;
    e.ptrFixups = Table(q, h->m_ptrFixCount);
    q += 8 * (size_t)h->m_ptrFixCount;
    e.relocs.resize(h->m_relocCount);
    for (uint32_t i = 0; i < h->m_relocCount; i++)
        e.relocs[i] = content::Le32(q + 4 * i);
    std::sort(e.relocs.begin(), e.relocs.end());
    for (const PackFixup& f : e.ptrFixups)
        lp->crossSlots += (f.ref & 0xFFFF0000u) != 0;

    lp->tr.reset(new PackTranslator(e));
    SetResolver(*lp->tr, [p, &sv](uint32_t id, uint32_t index, int type) -> void* {
        DataPack* o = SlotPack(p->m_slots.m_s, id, sv);
        return o ? OtherRootWord(o, index, type) : nullptr;
    }, 0);
    lp->tr->TranslateKnownRoots(RootsOf(lp->entry, lp->fileName).dataType);
    BuildRoot(p, *lp);
    p->m_texFixups = (DataPackFixup*)e.texFixups.data();
    p->m_links = (DataPackLink*)e.links.data();
    p->m_sndFixups = (DataPackFixup*)e.handleFixups.data();
    p->m_res = h->m_resCount ? (DataPackShaderRef*)lp->tr->GetArray(kRec_ShaderRef, h->m_res, h->m_resCount) : nullptr;
    p->m_texDescs = h->m_texCount ? (Gfx::TexHeader*)lp->tr->GetArray(kRec_TexHeader, h->m_texDescs, h->m_texCount)
                                  : nullptr;
    p->m_4c = (uintptr_t)(lp->tr->Data() + h->m_2c);
    p->m_58 = (uintptr_t)(lp->tr->Data() + h->m_44);
    std::lock_guard<std::mutex> g(g_lock);
    Packs()[p] = std::move(lp);
}

void ReloadSound64(PackStream& in, DataPack* p, PackServices& sv, DataPackHeader* h, bool (*abort)(void*), void* ctx)
{
    DataPackFileEntryHeader fh;
    in.Read(&fh, sizeof fh);
    h->m_sndSize = fh.m_sndSize;
    h->m_sndCount = fh.m_sndCount;
    if (fh.m_sndSize == 0)
        return;
    uint32_t size = fh.m_sndCount * 4;
    size += fh.m_sndSize + Pad32(size);
    char status = 0;
    p->m_sndBlock = sv.AllocSound((size_t)size + 0x60, &status);
    if (!p->m_sndBlock)
        return;
    uint8_t* data = (uint8_t*)AlignUp((uintptr_t)p->m_sndBlock, 6);
    for (uint32_t off = 0; off < size; off += 0x10000) {
        uint32_t n = std::min<uint32_t>(0x10000, size - off);
        // The original reads into a 64 KB buffer and copies it to the block's start (not to the aligned data).
        if (!in.Read((uint8_t*)p->m_sndBlock + off, n) || (abort && abort(ctx)))
            return;
    }
    p->m_sndData = AlignUp((uintptr_t)data + (uintptr_t)fh.m_sndCount * 4, 5);
    // The relocated slots are the descriptors' sample pointers: point the native descriptors at the new block.
    LoadedPack* lp = LoadedPackOf(p);
    if (!lp || !lp->soundDescs)
        return;
    uint8_t* snd = (uint8_t*)p->m_sndData;
    DataPackSound* d = (DataPackSound*)lp->soundDescs.get();
    for (uint32_t i = 0; i < fh.m_sndCount; i++) {
        uint32_t o = content::Le32(data + 4 * i);
        uint32_t k = (o - fh.m_sndDescs) / 0x20;
        if (o >= fh.m_sndDescs && (o - fh.m_sndDescs) % 0x20 == 0 && k < p->m_sndCount)
            d[k].m_samples = snd + content::Le32(snd + o);
    }
}

void RefreshTextures64(DataPack* p, PackServices& sv)
{
    LoadedPack* lp = LoadedPackOf(p);
    for (uint32_t i = 0; i < p->m_texCount; i++)
        p->m_tex[i] = sv.LoadTexture(p->m_texDescs[i]);
    if (lp)
        ApplyHandleFixups(p, *lp, p->m_texFixups, p->m_texFixCount, false, sv);
}

void Initialize64(DataPack* p, PackServices& sv)
{
    if (!p || !p->m_base)
        return;
    LoadedPack* lp = LoadedPackOf(p);
    RefreshTextures64(p, sv);
    if (lp)
        ApplyHandleFixups(p, *lp, p->m_sndFixups, p->m_sndFixCount, true, sv);
    for (uint32_t i = 0; i < p->m_resCount; i++)
        p->m_resIds[i] = sv.AddShader(p->m_res[i].m_def);
    for (uint32_t i = 0; i < p->m_linkCount; i++)
        sv.AddShape(lp ? lp->tr->NativeAt((uint32_t)p->m_links[i].m_key) : nullptr, p->m_resIds[p->m_links[i].m_index]);
}

void UnInitialize64(DataPack* p, PackServices& sv)
{
    if (!p->m_sounds)
        return;
    LoadedPack* lp = LoadedPackOf(p);
    for (uint32_t i = 0; i < p->m_linkCount; i++)
        sv.Unlink(lp ? lp->tr->NativeAt((uint32_t)p->m_links[i].m_key) : nullptr);
    for (uint32_t i = 0; i < p->m_resCount; i++)
        sv.ReleaseShader(p->m_res[i].m_def);
    for (uint32_t i = 0; i < p->m_texCount; i++)
        sv.UnloadTexture(p->m_tex[i]);
}

std::unique_ptr<LoadedQuad> LoadQuadPack64(PackStream& in, uint32_t size, PackServices& sv)
{
    std::unique_ptr<LoadedQuad> q(new LoadedQuad);
    std::vector<uint8_t> buf(size);
    in.Read(buf.data(), size);
    QuadPackFileHeader fh;
    memset(&fh, 0, sizeof fh);
    memcpy(&fh, buf.data(), std::min<size_t>(sizeof fh, size));
    q->headerMem.reset(new uint8_t[sizeof(QuadPackHeader)]());
    QuadPackHeader* h = (QuadPackHeader*)q->headerMem.get();
    q->header = h;
    h->m_hasData = fh.m_hasData; h->m_relocCount = fh.m_relocCount; h->m_texFixCount = fh.m_texFixCount;
    h->m_10 = fh.m_10; h->m_14 = fh.m_14; h->m_18 = fh.m_18; h->m_linkCount = fh.m_linkCount; h->m_gap = fh.m_gap;
    h->m_ptrFixCount = fh.m_ptrFixCount;
    for (int k = 0; k < 2; k++) {
        memcpy(h->m_slots[k].m_name, fh.m_slots[k].m_name, sizeof h->m_slots[k].m_name);
        h->m_slots[k].m_id = fh.m_slots[k].m_id;
        h->m_slots[k].m_pack = nullptr;
    }
    if (!fh.m_hasData)
        return q;
    PackFile::Entry& e = q->entry;
    e.header.assign(0x1E, 0);
    size_t off = sizeof fh;
    auto need = [&](size_t n) { return off + n <= buf.size(); };
    if (!need(8 * ((size_t)fh.m_texFixCount + fh.m_linkCount + fh.m_ptrFixCount) + 4 * (size_t)fh.m_relocCount + fh.m_gap))
        return q;
    e.texFixups = Table(buf.data() + off, fh.m_texFixCount);
    off += 8 * (size_t)fh.m_texFixCount;
    e.links = Table(buf.data() + off, fh.m_linkCount);
    off += 8 * (size_t)fh.m_linkCount;
    e.ptrFixups = Table(buf.data() + off, fh.m_ptrFixCount);
    off += 8 * (size_t)fh.m_ptrFixCount;
    e.relocs.resize(fh.m_relocCount);
    for (uint32_t i = 0; i < fh.m_relocCount; i++)
        e.relocs[i] = content::Le32(buf.data() + off + 4 * i);
    std::sort(e.relocs.begin(), e.relocs.end());
    off += 4 * (size_t)fh.m_relocCount + fh.m_gap;
    e.data.assign(buf.begin() + (ptrdiff_t)off, buf.end());
    for (const PackFixup& f : e.ptrFixups)
        q->crossSlots += (f.ref & 0xFFFF0000u) != 0;
    h->m_texFixups = (DataPackFixup*)e.texFixups.data();
    h->m_links = (DataPackLink*)e.links.data();
    q->tr.reset(new PackTranslator(e));
    SetResolver(*q->tr, [h, &sv](uint32_t id, uint32_t index, int type) -> void* {
        DataPack* o = SlotPack(h->m_slots, id, sv);
        return o ? OtherRootWord(o, index, type) : nullptr;
    }, 0);
    q->tr->TranslateKnownRoots();
    std::vector<uint32_t> models = ScanModelRecords(e);
    q->root0 = RootWord(e, *q->tr, models, 0, -1);
    q->root1 = RootWord(e, *q->tr, models, 1, -1);
    return q;
}

void RefreshQuadPack64(LoadedQuad& q, DataPack* pack, PackServices& sv)
{
    QuadPackHeader* h = q.header;
    if (!h || !q.tr)
        return;
    for (uint32_t i = 0; i < h->m_texFixCount; i++) {
        uint32_t ref = h->m_texFixups[i].m_ref, v = 0;
        if (ref & 0xFFFF0000u) {
            DataPack* o = SlotPack(h->m_slots, ref >> 16, sv);
            v = o && o->m_tex ? o->m_tex[ref & 0xFFFF] : 0;
        } else
            v = pack->m_tex[ref];
        if (!q.tr->PutWord(h->m_texFixups[i].m_offset, v))
            q.unplacedFixups++;
    }
    for (uint32_t i = 0; i < h->m_linkCount; i++)
        sv.AddShape(q.tr->NativeAt((uint32_t)h->m_links[i].m_key), pack->m_resIds[h->m_links[i].m_index]);
}

void ReleaseQuadPack64(LoadedQuad& q, PackServices& sv)
{
    if (!q.header || !q.tr)
        return;
    for (uint32_t i = 0; i < q.header->m_linkCount; i++)
        sv.Unlink(q.tr->NativeAt((uint32_t)q.header->m_links[i].m_key));
}

} } }
