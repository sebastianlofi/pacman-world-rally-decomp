#include "port/PackTranslate.h"

#include "port/PackSchema.h"
#include "port/PackSchema_Course.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "pmr/DataPack.h"
#include "pmr/PackRecords.h"

namespace pmr { namespace enh { namespace port {

using content::PackFile;

std::vector<uint32_t> ScanModelRecords(const PackFile::Entry& e)
{
    std::unordered_set<uint32_t> rel(e.relocs.begin(), e.relocs.end());
    for (const content::PackFixup& f : e.ptrFixups)
        if (!(f.ref & 0xFFFF0000u))
            rel.insert(f.offset);
    const uint8_t* d = e.data.data();
    uint32_t size = (uint32_t)e.data.size();
    std::vector<uint32_t> out;
    for (uint32_t o = 0; o + 0x40 <= size; o += 4) {
        if (content::Le16(d + o) != 0x601 || !rel.count(o + 4) || !rel.count(o + 8) || content::Le32(d + o + 4) != o + 0x40)
            continue;
        uint32_t nm = content::Le32(d + o + 8);
        if (nm >= size)
            continue;
        const uint8_t* s = d + nm;
        const uint8_t* end = (const uint8_t*)memchr(s, 0, std::min<size_t>(size - nm, 256));
        if (end && end - s >= 3 && memcmp(end - 3, ".gx", 3) == 0)
            out.push_back(o);
    }
    return out;
}

bool IsScriptTableRoot(const PackFile::Entry& e)
{
    std::unordered_set<uint32_t> rel(e.relocs.begin(), e.relocs.end()), tex;
    for (const content::PackFixup& f : e.ptrFixups)
        rel.insert(f.offset);
    for (const content::PackFixup& f : e.texFixups)
        tex.insert(f.offset);
    const uint8_t* d = e.data.data();
    uint64_t size = e.data.size();
    if (size < 8 || !rel.count(4))
        return false;
    uint32_t n = content::Le32(d), p = content::Le32(d + 4);
    if (n == 0 || n >= 0x1000 || p < 8 || (uint64_t)p + 8ull * n > size)
        return false;
    for (uint32_t k = 0; k < n; k++) {
        uint32_t v = p + 8 * k;
        if (!(rel.count(v) || tex.count(v)) || rel.count(v + 4) || tex.count(v + 4))
            return false;
    }
    return true;
}

PackTranslator::PackTranslator(const PackFile::Entry& e) : m_entry(e), m_data(e.data)
{
    for (uint32_t o : e.relocs)
        m_relocs.insert(o);
    for (const content::PackFixup& f : e.ptrFixups) {
        if (f.ref & 0xFFFF0000u)
            m_cross[f.offset] = f.ref;
        else
            m_relocs.insert(f.offset);
    }
}

uint32_t PackTranslator::Word(uint32_t o) const
{
    return (size_t)o + 4 <= m_data.size() ? content::Le32(m_data.data() + o) : 0;
}

uint8_t* PackTranslator::Alloc(size_t size)
{
    // 16-byte aligned, zeroed; one allocation per record or array (the loader's own heap would pool them).
    std::unique_ptr<uint8_t[]> p(new uint8_t[size + 16]());
    uint8_t* a = (uint8_t*)(((uintptr_t)p.get() + 15) & ~(uintptr_t)15);
    m_chunks.push_back(std::move(p));
    m_nativeBytes += size;
    {
        std::lock_guard<std::mutex> g(m_spanLock);
        m_allocs[(uintptr_t)a] = (uintptr_t)a + size;
    }
    return a;
}

void PackTranslator::Note(const uint8_t* native, int type, uint32_t off, size_t size)
{
    std::lock_guard<std::mutex> g(m_spanLock);
    m_byNative[(uintptr_t)native] = {type, off, size};
}

bool PackTranslator::Owns(const void* p) const
{
    uintptr_t a = (uintptr_t)p;
    if (a >= (uintptr_t)m_data.data() && a < (uintptr_t)m_data.data() + m_data.size())
        return true;
    std::lock_guard<std::mutex> g(m_spanLock);
    auto it = m_allocs.upper_bound(a);
    if (it == m_allocs.begin())
        return false;
    --it;
    return a < it->second;
}

bool PackTranslator::FileOffsetOf(const void* p, uint32_t* off) const
{
    uintptr_t a = (uintptr_t)p;
    if (a >= (uintptr_t)m_data.data() && a < (uintptr_t)m_data.data() + m_data.size()) {
        *off = (uint32_t)(a - (uintptr_t)m_data.data());
        return true;
    }
    Span s;
    uintptr_t start;
    {
        std::lock_guard<std::mutex> g(m_spanLock);
        auto it = m_byNative.upper_bound(a);
        if (it == m_byNative.begin())
            return false;
        --it;
        start = it->first;
        s = it->second;
    }
    size_t in = a - start;
    if (in >= s.size)
        return false;
    if (s.type == kPtrList) {
        if (in % sizeof(void*))
            return false;
        *off = s.off + (uint32_t)(in / sizeof(void*)) * 4;
        return true;
    }
    if (in == 0) {
        *off = s.off;
        return true;
    }
    const PackRecordType& t = PackRecord(s.type);
    for (int i = 0; i < t.fieldCount; i++) {
        const PackField& f = t.fields[i];
        if (in < f.nativeOffset || in >= (size_t)f.nativeOffset + f.nativeSize)
            continue;
        size_t d = in - f.nativeOffset;
        if (f.kind == FieldKind::Scalar ? d >= f.fileSize : d != 0)
            return false;
        *off = s.off + f.fileOffset + (uint32_t)d;
        return true;
    }
    return false;   // padding
}

void* PackTranslator::AddressAt(uint32_t off)
{
    auto it = m_byOffset.find(off);
    if (it != m_byOffset.end())
        return it->second.native;
    return NativeAt(off);
}

uint32_t PackTranslator::Count(int type, uint32_t off, int countOff) const
{
    if (countOff == kCountFromParent) {
        auto it = m_passed.find(((uint64_t)type << 32) | off);
        return it != m_passed.end() ? it->second : 0;
    }
    if (countOff < 0)
        return 1;
    const PackField* f = FieldAt(type, (uint32_t)countOff);
    uint32_t o = off + (uint32_t)countOff;
    if (!f || (size_t)o + f->fileSize > m_data.size())
        return 0;
    const uint8_t* p = m_data.data() + o;
    return f->fileSize == 1 ? *p : f->fileSize == 2 ? content::Le16(p) : content::Le32(p);
}

void* PackTranslator::Get(int type, uint32_t off)
{
    uint64_t key = ((uint64_t)type << 32) | off;
    auto it = m_byKey.find(key);
    if (it != m_byKey.end())
        return it->second;
    const PackRecordType& t = PackRecord(type);
    if ((size_t)off + t.fileSize > m_data.size())
        return nullptr;
    uint8_t* n = Alloc(t.nativeSize);
    m_byKey[key] = n;
    m_fileOf[n] = off;
    Note(n, type, off, t.nativeSize);
    m_byOffset[off] = {type, off, n};
    m_records.push_back({type, off, n});
    m_pending.push_back({type, off, n});
    Drain();
    return n;
}

// Records are filled breadth first: every record of an array is registered before any record it points to is
// filled, so a pointer to an element (a tile, reached from a volume list or a quadrant) finds the array's record
// instead of making a second, standalone copy (counted in `conflicts`).
void PackTranslator::Drain()
{
    if (m_draining)
        return;
    m_draining = true;
    while (!m_pending.empty()) {
        Rec r = m_pending.front();
        m_pending.pop_front();
        Fill(r.type, r.off, r.native);
    }
    m_draining = false;
}

void* PackTranslator::GetArray(int type, uint32_t off, uint32_t n)
{
    const PackRecordType& t = PackRecord(type);
    if (n == 0 || (size_t)off + (size_t)t.fileSize * n > m_data.size())
        return nullptr;
    uint64_t key0 = ((uint64_t)type << 32) | off;
    auto it = m_byKey.find(key0);
    if (it != m_byKey.end())
        return it->second;  // the same array again (an array reached twice keeps its first length)
    uint8_t* a = Alloc((size_t)t.nativeSize * n);
    for (uint32_t i = 0; i < n; i++) {
        uint32_t o = off + i * t.fileSize;
        uint8_t* e = a + (size_t)i * t.nativeSize;
        uint64_t key = ((uint64_t)type << 32) | o;
        if (m_byKey.count(key))
            m_conflicts++;
        m_byKey[key] = e;
        m_fileOf[e] = o;
        Note(e, type, o, t.nativeSize);
        m_byOffset[o] = {type, o, e};
        m_records.push_back({type, o, e});
    }
    for (uint32_t i = 0; i < n; i++)
        m_pending.push_back({type, off + i * t.fileSize, a + (size_t)i * t.nativeSize});
    Drain();
    return a;
}

void PackTranslator::Fill(int type, uint32_t off, uint8_t* native)
{
    const PackRecordType& t = PackRecord(type);
    for (int i = 0; i < t.fieldCount; i++) {
        const PackField& f = t.fields[i];
        uint8_t* dst = native + f.nativeOffset;
        uint32_t slot = off + f.fileOffset;
        if (f.kind == FieldKind::Scalar) {
            memcpy(dst, m_data.data() + slot, f.fileSize);
            continue;
        }
        void* p = nullptr;
        uint32_t v = Word(slot);
        if (m_relocs.count(slot)) {
            uint32_t n = Count(type, off, f.countOffset);
            int target = FieldTarget(f, m_data.data(), (uint32_t)m_data.size(), off, v);
            FieldKind kind = (f.kind == FieldKind::Ptr || f.kind == FieldKind::PtrArray) && target < 0 ? FieldKind::Opaque
                                                                                                         : f.kind;
            switch (kind) {
            case FieldKind::Ptr:
                if (f.countOffset >= 0)
                    m_passed[((uint64_t)target << 32) | v] = n;
                p = Get(target, v);
                break;
            case FieldKind::PtrArray:
                p = GetArray(target, v, n);
                if (p && f.strideNative >= 0) {   // the record's element size: the native one
                    uint32_t ns = PackRecord(target).nativeSize;
                    memcpy(native + f.strideNative, &ns, 4);
                }
                break;
            case FieldKind::PtrPtrArray: {
                void** arr = (void**)Alloc(sizeof(void*) * (n ? n : 1));
                for (uint32_t k = 0; k < n; k++) {
                    uint32_t ps = v + 4 * k;
                    if (!m_relocs.count(ps)) {
                        if (f.valueElements && !m_cross.count(ps))
                            m_valueElems[ps] = &arr[k];     // a texture fixup there lands in this element
                        arr[k] = m_cross.count(ps) ? Cross(ps, FieldTarget(f, m_data.data(), (uint32_t)m_data.size(),
                                                                            off, Word(ps)), false)
                                                   : f.valueElements ? (void*)(uintptr_t)Word(ps) : nullptr;
                        continue;
                    }
                    int et = FieldTarget(f, m_data.data(), (uint32_t)m_data.size(), off, Word(ps));
                    arr[k] = et >= 0 ? Get(et, Word(ps)) : m_data.data() + Word(ps);
                }
                p = arr;
                m_fileOf[arr] = v;
                Note((const uint8_t*)arr, kPtrList, v, sizeof(void*) * n);
                break;
            }
            default:    // Blob / Opaque: the bytes stay in the data block
                p = m_data.data() + v;
                break;
            }
        }
        else if (m_cross.count(slot))
            p = Cross(slot, f.kind == FieldKind::Ptr || f.kind == FieldKind::PtrArray
                                ? FieldTarget(f, m_data.data(), (uint32_t)m_data.size(), off, v)
                                : -1,
                      f.kind == FieldKind::Opaque);
        else if (f.kind == FieldKind::Opaque || (f.valueElements && f.kind == FieldKind::Ptr))
            p = (void*)(uintptr_t)v;    // not a pointer here (e.g. a script value that is a texture handle)
        memcpy(dst, &p, sizeof p);
    }
}

// A cross-pack slot: the other pack's word through the resolver; without one, null (an untyped member keeps the
// file's word, as before the resolver existed).
void* PackTranslator::Cross(uint32_t slot, int target, bool opaque)
{
    void* p = nullptr;
    if (m_resolver) {
        uint32_t ref = m_cross[slot];
        p = m_resolver(ref >> 16, ref & 0xFFFF, target);
    } else if (opaque)
        p = (void*)(uintptr_t)Word(slot);
    m_crossNative[slot] = p;
    return p;
}

void* PackTranslator::RootTarget(uint32_t index, int type)
{
    uint32_t slot = 4 * index;
    if ((size_t)slot + 4 > m_data.size())
        return nullptr;
    if (!m_relocs.count(slot))
        return (void*)-1;
    uint32_t w = Word(slot);
    if (type >= 0)
        return Get(type, w);
    auto it = m_byOffset.find(w);
    if (it != m_byOffset.end())
        return it->second.native;
    if (std::binary_search(m_models.begin(), m_models.end(), w))
        return Get(kRec_ShapeHeader, w);
    return (void*)-1;
}

void* PackTranslator::NativeAt(uint32_t off)
{
    auto ve = m_valueElems.find(off);
    if (ve != m_valueElems.end())
        return ve->second;  // a value element (little-endian: the word lands in the low half)
    auto it = m_byOffset.upper_bound(off);
    if (it != m_byOffset.begin()) {
        --it;
        const Rec& r = it->second;
        const PackRecordType& t = PackRecord(r.type);
        if (off < r.off + t.fileSize) {
            uint32_t in = off - r.off;
            for (int i = 0; i < t.fieldCount; i++) {
                const PackField& f = t.fields[i];
                if (in >= f.fileOffset && in < f.fileOffset + f.fileSize) {
                    // A scalar member, or an untyped or pointer-or-value pointer-sized member that holds a handle
                    // (little-endian: the handle lands in the low half of the zero-extended value).
                    bool handle = (f.kind == FieldKind::Opaque || (f.valueElements && f.kind == FieldKind::Ptr)) &&
                                  in == f.fileOffset && !m_relocs.count(off) && !m_cross.count(off);
                    return f.kind == FieldKind::Scalar || handle ? r.native + f.nativeOffset + (in - f.fileOffset)
                                                                 : nullptr;
                }
            }
            return nullptr;     // padding between members
        }
    }
    return m_data.data() + off;
}

bool PackTranslator::PutWord(uint32_t off, uint32_t value)
{
    uint8_t* n = (uint8_t*)NativeAt(off);
    if (!n || (size_t)off + 4 > m_data.size())
        return false;
    memcpy(n, &value, 4);
    if (n != m_data.data() + off)
        content::PutLe32(m_data.data() + off, value);
    return true;
}

void PackTranslator::TranslateKnownRoots(int rootType)
{
    const PackFile::Entry& e = m_entry;
    if (e.H(5))
        GetArray(kRec_TexHeader, e.H(6), e.H(5));
    if (e.H(12))
        GetArray(kRec_ShaderRef, e.H(15), e.H(12));
    int root = rootType != kRootByShape ? rootType : IsScriptTableRoot(e) ? (int)kRec_ScriptTable : CourseRootRecord(e);
    if (root >= 0)
        Get(root, 0);
    // Models: reached through the typed records; the signature scan adds the ones no typed record reaches yet.
    m_models = ScanModelRecords(e);
    for (uint32_t o : m_models) {
        if (m_byKey.count(((uint64_t)kRec_ShapeHeader << 32) | o))
            m_modelsByRecords++;
        else
            Get(kRec_ShapeHeader, o);
    }
    // Texture fixups, as RefreshTextures does them, into the native member and into the data (the 32-bit picture).
    for (const content::PackFixup& f : e.texFixups) {
        if (f.ref & 0xFFFF0000u)
            continue;   // another pack's texture
        uint32_t handle = (f.ref & 0xFFFF) + 1;
        uint8_t* n = (uint8_t*)NativeAt(f.offset);
        if (!n || (size_t)f.offset + 4 > m_data.size()) {
            m_unplaced.push_back(f.offset);
            continue;
        }
        memcpy(n, &handle, 4);
        content::PutLe32(m_data.data() + f.offset, handle);
        m_texFixupsApplied++;
    }
}

void PackTranslator::Verify(TranslateStats& st) const
{
    auto miss = [&](const std::string& s) {
        st.mismatches++;
        if (st.samples.size() < 10)
            st.samples.push_back(s);
    };
    char buf[200];
    st.records = m_records.size();
    st.nativeBytes = m_nativeBytes;
    st.conflicts = m_conflicts;
    st.texFixupsApplied = m_texFixupsApplied;
    st.modelsByRecords = m_modelsByRecords;
    for (const content::PackFixup& f : m_entry.texFixups)
        if (!(f.ref & 0xFFFF0000u))
            st.texFixups++;
    for (uint32_t o : m_unplaced) {
        auto it = m_byOffset.upper_bound(o);
        --it;
        snprintf(buf, sizeof buf, "texture fixup at 0x%X: not on a scalar member (%s at 0x%X + 0x%X)", o,
                 PackRecord(it->second.type).name, it->first, o - it->first);
        st.samples.push_back(buf);
    }
    for (const Rec& r : m_records) {
        const PackRecordType& t = PackRecord(r.type);
        for (int i = 0; i < t.fieldCount; i++) {
            const PackField& f = t.fields[i];
            const uint8_t* nf = r.native + f.nativeOffset;
            uint32_t slot = r.off + f.fileOffset;
            st.fields++;
            if (f.kind == FieldKind::Scalar) {
                // A member a PtrArray field names as its stride holds the elements' native size (Translate's PtrArray).
                const PackField* sf = nullptr;
                for (int k = 0; k < t.fieldCount && !sf; k++)
                    if (t.fields[k].kind == FieldKind::PtrArray && t.fields[k].strideNative == (int)f.nativeOffset)
                        sf = &t.fields[k];
                if (sf) {
                    uint32_t w = Word(r.off + sf->fileOffset), ns;
                    int target = m_relocs.count(r.off + sf->fileOffset)
                                     ? FieldTarget(*sf, m_data.data(), (uint32_t)m_data.size(), r.off, w) : -1;
                    memcpy(&ns, nf, 4);
                    if (target >= 0 && ns == PackRecord(target).nativeSize)
                        continue;
                }
                if (memcmp(nf, m_data.data() + slot, f.fileSize)) {
                    snprintf(buf, sizeof buf, "%s at 0x%X: %s differs", t.name, r.off, f.name);
                    miss(buf);
                }
                continue;
            }
            const void* p;
            memcpy(&p, nf, sizeof p);
            uint32_t w = Word(slot);
            bool rel = m_relocs.count(slot) != 0;
            bool ok;
            if (m_cross.count(slot)) {
                auto c = m_crossNative.find(slot);
                ok = c != m_crossNative.end() && c->second == p && (p || !m_resolver);
                st.crossSlots++;
                st.crossResolved += p != nullptr && m_resolver;
            } else if (!rel)
                ok = f.kind == FieldKind::Opaque || (f.valueElements && f.kind == FieldKind::Ptr) ? (uintptr_t)p == w
                                                                                                   : p == nullptr;
            else if (f.kind == FieldKind::Blob || f.kind == FieldKind::Opaque ||
                     ((f.kind == FieldKind::Ptr || f.kind == FieldKind::PtrArray) &&
                      FieldTarget(f, m_data.data(), (uint32_t)m_data.size(), r.off, w) < 0))
                ok = p == m_data.data() + w;
            else {
                auto it = m_fileOf.find(p);
                ok = p == nullptr ? Count(r.type, r.off, f.countOffset) == 0 : it != m_fileOf.end() && it->second == w;
                if (ok && p && f.kind == FieldKind::PtrPtrArray) {
                    uint32_t n = Count(r.type, r.off, f.countOffset);
                    const void* const* arr = (const void* const*)p;
                    for (uint32_t k = 0; k < n && ok; k++) {
                        uint32_t ev = Word(w + 4 * k);
                        if (m_relocs.count(w + 4 * k) &&
                            FieldTarget(f, m_data.data(), (uint32_t)m_data.size(), r.off, ev) < 0) {
                            ok = arr[k] == m_data.data() + ev;
                            continue;
                        }
                        if (m_cross.count(w + 4 * k)) {
                            auto c = m_crossNative.find(w + 4 * k);
                            ok = c != m_crossNative.end() && c->second == arr[k] && (arr[k] || !m_resolver);
                            st.crossSlots++;
                            st.crossResolved += arr[k] != nullptr && m_resolver;
                            continue;
                        }
                        auto e = arr[k] ? m_fileOf.find(arr[k]) : m_fileOf.end();
                        ok = m_relocs.count(w + 4 * k) ? (e != m_fileOf.end() && e->second == ev)
                                                       : arr[k] == (f.valueElements ? (const void*)(uintptr_t)ev : nullptr);
                    }
                }
            }
            if (!ok) {
                snprintf(buf, sizeof buf, "%s at 0x%X: %s (file 0x%X) does not map back", t.name, r.off, f.name, w);
                miss(buf);
            }
        }
    }
    // Every model's meshes through the native pointers, against the file's offsets.
    const uint8_t* d = m_data.data();
    for (uint32_t mo : m_models) {
        auto it = m_byKey.find(((uint64_t)kRec_ShapeHeader << 32) | mo);
        if (it == m_byKey.end())
            continue;
        const sbi::Shape::Header* h = (const sbi::Shape::Header*)it->second;
        st.models++;
        uint32_t lodsOff = Word(mo + 4);
        for (uint32_t l = 0; l < h->m_lodCount; l++) {
            const sbi::Shape::Lod& lod = h->m_lods[l];
            uint32_t primsOff = Word(lodsOff + 8 * l + 4);
            for (uint32_t k = 0; k < lod.m_count; k++) {
                const sbi::Shape::Prim* pr = lod.m_prims[k];
                uint32_t po = Word(primsOff + 4 * k);
                if (!pr)
                    continue;
                st.meshes++;
                st.vertices += pr->m_vertexCount;
                uint32_t pos = Word(po + 0x44), uv = Word(po + 0x50);
                if (pr->m_positions && memcmp(pr->m_positions, d + pos, (size_t)pr->m_vertexCount * 12)) {
                    snprintf(buf, sizeof buf, "mesh 0x%X: positions differ", po);
                    miss(buf);
                }
                if (pr->m_uvs && memcmp(pr->m_uvs, d + uv, (size_t)pr->m_vertexCount * 8)) {
                    snprintf(buf, sizeof buf, "mesh 0x%X: UVs differ", po);
                    miss(buf);
                }
                uint32_t drawsOff = Word(po + 0x5C), tri = 0;
                for (uint32_t q = 0; q < pr->m_drawCount; q++) {
                    tri += pr->m_draws[q].m_triangles;
                    if (pr->m_draws[q].m_first != Word(drawsOff + 16 * q + 4)) {
                        snprintf(buf, sizeof buf, "mesh 0x%X: draw %u differs", po, q);
                        miss(buf);
                    }
                }
                if (pr->m_type != 2 && tri * 3 > pr->m_vertexCount) {
                    snprintf(buf, sizeof buf, "mesh 0x%X: %u triangles for %u vertices", po, tri, pr->m_vertexCount);
                    miss(buf);
                }
            }
        }
    }
}

} } }
