// The roots of a pack entry: where the typed walk starts. Shared by the census
// (PackCensus), the translator's check (pmr_pack_census translate) and the 64-bit loader (PackLoader).
//
//  - the texture table (header word 6, count word 5) and the shader table (word 15, count word 12);
//  - the record at data + 0 (what DataPack::m_base points to after loading: consumers read it as `*(T**)pack`).
//    Its type comes from the rule table in PackRoots.cpp (pack kind and group -> record type); without a rule it
//    is a DataPackScriptTable when IsScriptTableRoot says so, else untyped;
//  - models found by signature (ScanModelRecords), until the records that point to them are typed.
#pragma once

#include "content/Pack.h"

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace port {

struct PackRootRule
{
    const char* kind;   // PackKind(): "course", "arena", else the file name without extension ("Intrface")
    int group;          // entry group (directory m_index), -1 = any
    int rootType;       // record type of data + 0 (PackSchema.h id)
};

struct PackRoots
{
    uint32_t texTable = 0, texCount = 0;    // TexHeader array
    uint32_t resTable = 0, resCount = 0;    // DataPackShaderRef array
    int dataType = -1;                      // record type at data + 0, -1 = untyped (or no data)
    bool dataTypeFromRule = false;
    std::vector<uint32_t> models;           // sbi::Shape::Header offsets (signature scan)
};

// `fileName` with or without directory / extension ("Intrface.xpc", "Intrface").
PackRoots RootsOf(const content::PackFile::Entry& e, const std::string& fileName);
// The rule for (kind, group), or nullptr.
const PackRootRule* FindRootRule(const std::string& kind, uint32_t group);

} } }
