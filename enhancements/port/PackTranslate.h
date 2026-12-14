// 64-bit pack loading: native records built from a pack entry's 32-bit records,
// driven by the schema (PackSchema.h). Records are translated once (file offset -> native address); typed pointers
// point to translated records, pointer-free data (vertex arrays, names, key tables, pixels) stays in the loaded data
// block, which the translator owns. Fixups go through the same map: a texture fixup's data offset becomes the native
// field it lands in (NativeAt).
//
// Works on every target: on x86-32 the native layout equals the file's, so the result is what the original's in-place
// relocation gives. Verify() checks every translated field against the file (scalars byte for byte, pointers by
// mapping them back to file offsets) and walks every model's meshes through the native pointers.
#pragma once

#include "content/Pack.h"

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pmr { namespace enh { namespace port {

struct TranslateStats
{
    uint64_t records = 0, nativeBytes = 0, fields = 0, mismatches = 0;
    uint64_t models = 0, meshes = 0, vertices = 0;
    uint64_t modelsByRecords = 0;   // models reached through typed records (the rest only by the signature scan)
    uint64_t texFixups = 0, texFixupsApplied = 0;
    uint64_t conflicts = 0;     // a record reached both alone and as an array element
    uint64_t crossSlots = 0, crossResolved = 0;     // cross-pack fixups on pointer members of typed records
    std::vector<std::string> samples;
};

// Data offsets of model records (sbi::Shape::Header, version 0x601, name "*.gx"), found by signature: the roots for
// meshes until the records that point to models are typed.
std::vector<uint32_t> ScanModelRecords(const content::PackFile::Entry& e);
// Whether data + 0 is a script table (DataPackScriptTable: {count, entries}, every value relocated or a texture
// handle, no key relocated) rather than another root record (a course's level, gShared's model list).
bool IsScriptTableRoot(const content::PackFile::Entry& e);

// A cross-pack pointer fixup's target: word `index` of the data of the pack with id `packId` (the entry's slot), as
// that pack's translation made it, for a member of record type `recordType` (-1: untyped / any). nullptr = unresolved.
using CrossResolver = std::function<void*(uint32_t packId, uint32_t index, int recordType)>;

class PackTranslator
{
public:
    explicit PackTranslator(const content::PackFile::Entry& e);

    // Cross-pack pointer fixups on typed members get their native pointer from `r` (set before translating; without
    // a resolver they stay null, or keep the file's word in an untyped member).
    void SetCrossResolver(CrossResolver r) { m_resolver = std::move(r); }
    // Word `index` of the data as a native pointer, when it is relocated: the record of `type` it points to
    // (translated on demand), or for `type` -1 the typed record or model at its target; (void*)-1 when this
    // translation has no record for it (not relocated, or an untyped target: the caller decides).
    void* RootTarget(uint32_t index, int type);

    // The native record of `type` at data offset `off` (translated with everything it points to on first use).
    void* Get(int type, uint32_t off);
    // A contiguous native array of `n` records.
    void* GetArray(int type, uint32_t off, uint32_t n);
    // Texture table, shader table, the record at data + 0, and the models found by ScanModelRecords that no typed
    // record reaches; then the texture fixups (with handle = texture index + 1, standing in for
    // GFX_Base::LoadTexture). `rootType`: the type of data + 0 (PackRoots' rule, -1 = untyped); kRootByShape = a
    // script table or a level by its shape (IsScriptTableRoot / CourseRootRecord).
    static constexpr int kRootByShape = -2;
    void TranslateKnownRoots(int rootType = kRootByShape);
    // The native address of the byte at data offset `off`: inside a translated record's member, else in the data.
    void* NativeAt(uint32_t off);
    // Writes a fixup's u32 value (texture / sound handle) at data offset `off`, as DataPack_Base does in place: into
    // the native member there (NativeAt) and into the data (the 32-bit picture Verify compares with). False when
    // `off` is on a pointer member or padding of a typed record, or outside the data.
    bool PutWord(uint32_t off, uint32_t value);

    void Verify(TranslateStats& st) const;

    // Pack ownership (what the original's range test [m_base, m_base + data size) asks of an in-place pack, whose
    // records all sit in its data section): whether `p` points into this translation's memory, i.e. into a translated
    // record or pointer list (one allocation each) or into the data block.
    bool Owns(const void* p) const;
    // The data offset of the byte `p` points to (the original's `p - m_base`): in the data block, at a translated
    // record's start, inside one of its scalar members or at a pointer member's start, or at an element of a
    // translated pointer list. False for anything else (padding, inside a pointer, not this translation's).
    bool FileOffsetOf(const void* p, uint32_t* off) const;
    // The native address of data offset `off` (the original's `m_base + off`): the record translated at that offset,
    // else NativeAt(off) (a scalar member or the data block); nullptr on a pointer member or padding.
    void* AddressAt(uint32_t off);

    const uint8_t* Data() const { return m_data.data(); }
    const std::vector<uint32_t>& Models() const { return m_models; }

private:
    struct Rec { int type; uint32_t off; uint8_t* native; };
    const content::PackFile::Entry& m_entry;
    std::vector<uint8_t> m_data;                        // the loaded data section (blob)
    std::unordered_set<uint32_t> m_relocs;              // local relocations and pointer fixups with ref 0
    std::unordered_map<uint32_t, uint32_t> m_cross;     // pointer fixups into other packs: slot -> ref
    std::unordered_map<uint32_t, void*> m_crossNative;  // what Fill put in a cross slot of a typed member
    CrossResolver m_resolver;
    std::unordered_map<uint64_t, uint8_t*> m_byKey;     // type << 32 | off -> native
    std::unordered_map<const void*, uint32_t> m_fileOf; // native record -> file offset
    std::map<uint32_t, Rec> m_byOffset;                 // file offset -> record (for NativeAt)
    std::unordered_map<uint64_t, uint32_t> m_passed;    // type << 32 | off -> count from the pointing record
    std::unordered_map<uint32_t, void**> m_valueElems;  // file offset -> native element (valueElements lists)
    std::vector<Rec> m_records;
    std::vector<std::unique_ptr<uint8_t[]>> m_chunks;
    // Every allocation (Alloc: start -> end) and every translated record / pointer list by native address (start ->
    // {type, file offset, native size}; type kPtrList for a PtrPtrArray's list), for Owns / FileOffsetOf. Guarded by
    // m_spanLock: a resolver on the loader thread can translate into this pack while the game thread asks.
    static constexpr int kPtrList = -3;
    struct Span { int type; uint32_t off; size_t size; };
    std::map<uintptr_t, uintptr_t> m_allocs;
    std::map<uintptr_t, Span> m_byNative;
    mutable std::mutex m_spanLock;
    void Note(const uint8_t* native, int type, uint32_t off, size_t size);
    std::vector<uint32_t> m_models;
    std::vector<uint32_t> m_unplaced;   // texture fixups that hit no scalar member of a typed record
    uint64_t m_nativeBytes = 0, m_conflicts = 0, m_texFixupsApplied = 0, m_modelsByRecords = 0;

    uint32_t Word(uint32_t o) const;
    uint8_t* Alloc(size_t size);
    void Fill(int type, uint32_t off, uint8_t* native);
    void* Cross(uint32_t slot, int target, bool opaque);
    uint32_t Count(int type, uint32_t off, int countOff) const;
    void Drain();
    std::deque<Rec> m_pending;  // allocated, not filled yet (Drain fills them breadth first)
    bool m_draining = false;
};

} } }
