// The pack record schema: for every record type that occurs in a pack's data
// section, each member with its offset and size in the file (the 32-bit layout) and in this build's struct, and what
// kind of value it holds. Built from the decomp's record definitions (pmr/DataPack.h, pmr/PackRecords.h): the native
// column is offsetof / sizeof of this compile; the file column is written in the table and checked against the
// natural layout whenever the table is compiled for a 32-bit target (PMR_LAYOUT32).
//
// Used by the relocation census (PackCensus.h: which relocated slots the schema explains) and by the 64-bit
// translator (PackTranslate.h: native records from the file's records).
#pragma once

#include <cstddef>
#include <cstdint>

namespace pmr { namespace enh { namespace port {

enum class FieldKind : uint8_t
{
    Scalar,         // bytes copied as they are (integers, floats, arrays of them, handles)
    Ptr,            // pointer to one record of type `target`
    PtrArray,       // pointer to `count` records of type `target`, contiguous
    PtrPtrArray,    // pointer to `count` pointers, each to one record of type `target` (0 allowed)
    Blob,           // pointer to pointer-free bytes (vertex arrays, strings, key tables): stays in the loaded data
    Opaque,         // a pointer whose target type is not typed yet (the census follows it generically)
};

struct PackField
{
    const char* name;
    uint32_t fileOffset, fileSize;      // in the pack
    uint32_t nativeOffset, nativeSize;  // in this build's struct
    FieldKind kind;
    int target;                         // record type (Ptr / PtrArray / PtrPtrArray), else -1
    int countOffset;                    // file offset of the count member in the same record, -1 = one / none;
                                        // kCountFromParent: the count the pointing record's Ptr member passes
                                        // (a Ptr with countOffset >= 0 passes that member's value to its target)
    // Ptr / PtrArray / PtrPtrArray whose record type depends on the data (a tile list's m_type, a tile pointer's
    // target tile): returns the type for the record at data offset `record` whose member points to `target` (for a
    // PtrPtrArray: each element's target), or -1 (then followed like Opaque). `target` above is -1.
    int (*select)(const uint8_t* data, uint32_t size, uint32_t record, uint32_t target) = nullptr;
    // PtrPtrArray: an element that is not relocated is a value, not a null pointer (a list of texture handles and
    // model pointers, Script_Attach::m_frames); the census accepts it and the translator keeps it as it is.
    // Ptr: the member itself is pointer-or-value (a TAC tile selection's tile or id, a compare's literal or operand):
    // a word that is not relocated is kept as a value, a relocated one is typed like any Ptr.
    bool valueElements = false;
    // PtrArray: the native offset of a u32 element-size member of the same record (a tile list's m_size, the stride
    // World_Process::GetTileOfType / GetTilesOfType hand out), which gets the translated elements' native size, or -1.
    int strideNative = -1;
};

// PackField::countOffset of an array member whose count is not in its own record but in the record pointing to it
// (a quadrant's m_28 counts the GX tiles of its m_base record's list).
constexpr int kCountFromParent = -2;

struct PackRecordType
{
    const char* name;
    uint32_t fileSize, nativeSize, nativeAlign;
    const PackField* fields;
    int fieldCount;
};

// Record type ids (indices into PackRecordTypes()).
enum PackRecordId
{
    kRec_DrawCmd,
    kRec_ShapeDraw,
    kRec_ShapePrim,
    kRec_ShapeLod,
    kRec_ShapeHeader,
    kRec_ShaderColorKey,
    kRec_ShaderScrollKey,
    kRec_ShaderAnim,
    kRec_ShaderDef,
    kRec_TexHeader,
    kRec_ShaderRef,
    kRec_Sound,
    kRec_Script,
    kRec_ScriptTable,
    kRec_Count
};

// Record types defined in the other record headers (pmr/PackRecords_*.h) take ids from a range of their own, each
// listed once in PackSchema.cpp (kExtensions). A range's table is an array of PackRecordType indexed by id - base.
enum PackRecordRange
{
    kRec_CourseBase = 0x100,    // PackSchema_Course.h (pmr/PackRecords_Course.h): course / arena level records
    kRec_ScriptBase = 0x200,    // PackSchema_Script.h (pmr/PackRecords_Script.h): interface / kart script records
    kRec_InterfaceBase = 0x300, // front-end / interface records
    kRec_ThingBase = 0x400,     // PackSchema_Thing.h (pmr/PackRecords_Thing.h): item / slave / motion / event records
    kRec_RangeSize = 0x100,
};
struct PackRecordTable
{
    int base;
    int count;
    const PackRecordType* types;
};

const PackRecordType& PackRecord(int id);
constexpr bool IsPointer(FieldKind k) { return k != FieldKind::Scalar; }
// Whether `id` names a record type (base table or a registered range).
bool IsPackRecord(int id);
// Every record type id, base table first.
int PackRecordIds(int* out, int max);
// Every field in order, inside the record, non-overlapping, pointers 4 bytes in the file; on a 32-bit target also
// native == file for every offset and size (each table static_asserts this for all its types).
constexpr bool CheckPackRecordType(const PackRecordType& t)
{
    uint32_t end = 0;
    for (int i = 0; i < t.fieldCount; i++) {
        const PackField& f = t.fields[i];
        if (f.fileOffset < end || f.fileOffset + f.fileSize > t.fileSize)
            return false;
        if (IsPointer(f.kind) && (f.fileSize != 4 || f.nativeSize != sizeof(void*)))
            return false;
        if (!IsPointer(f.kind) && f.fileSize != f.nativeSize)
            return false;
        if (sizeof(void*) == 4 && (f.nativeOffset != f.fileOffset || t.nativeSize != t.fileSize))
            return false;
        end = f.fileOffset + f.fileSize;
    }
    return true;
}

// The record type member `f` of the record at `record` points to when it holds `target` (f.select, else f.target).
inline int FieldTarget(const PackField& f, const uint8_t* data, uint32_t size, uint32_t record, uint32_t target)
{
    return f.select ? f.select(data, size, record, target) : f.target;
}
// The field of record `id` at file offset `off` (exactly), or nullptr.
const PackField* FieldAt(int id, uint32_t off);

} } }
