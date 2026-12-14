// Relocation census. For one pack entry: walk the typed records
// from the roots the loader knows (texture table, shader table, the data section's root, plus a signature scan for
// models no typed record reaches yet), and account for every relocated slot (relocations and
// pointer fixups):
//  - covered: the slot is a pointer member of a typed record (the schema, PackSchema.h);
//  - missing member: the slot lies inside a typed record but on no pointer member (the definition is incomplete);
//  - unknown: the slot is in an untyped object. Untyped objects are found generically (an object starts at a
//    relocation target) and grouped by the typed member, root or scan that first reaches them through pointers.
// Errors: a typed pointer member that holds a non-zero value without being relocated, a record outside the data.
// The groups sorted by slot count are the record types to type next.
#pragma once

#include "content/Pack.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace port {

struct CensusGroup
{
    uint64_t slots = 0;     // unknown relocated slots reached first from this group's label
    uint64_t objects = 0;   // untyped objects (relocation targets) they are in
    std::string example;    // "<entry> @0x<object>": the first object of the group (for looking at it)
};

struct CensusResult
{
    std::string name;                       // "CG_l1.xpc 4/0"
    uint64_t slots = 0;                     // relocated slots: relocations + pointer fixups (unique offsets)
    uint64_t crossSlots = 0;                // pointer fixups that take a word of another pack
    uint64_t covered = 0;                   // slots on pointer members of typed records
    uint64_t records = 0;                   // typed records visited
    std::map<std::string, uint64_t> coveredByType;
    std::map<std::string, uint64_t> recordsByType;
    std::map<std::string, CensusGroup> unknown;     // label -> slots / objects
    uint64_t missingMember = 0;             // unknown slots inside typed records (included in `unknown`)
    uint64_t errors = 0;
    std::vector<std::string> errorSamples;  // the first few, with offsets
    // Other tables of the entry, checked against the typed records.
    uint64_t texFixups = 0, texFixupsTyped = 0;     // targets inside typed records
    uint64_t sndFixups = 0, sndFixupsTyped = 0;
    uint64_t links = 0, linksTyped = 0;             // key - 0x18 is a typed sbi::Shape::Prim
    uint64_t soundRelocs = 0, soundRelocsTyped = 0; // = DataPackSound::m_samples of a descriptor
    uint64_t models = 0, modelsByRecords = 0;      // models found by signature / reached through typed records
};

// `kind` prefixes the root labels, so that the same root of the same kind of pack aggregates across files (e.g.
// "course 4/0", "kart 0/*": PackKind()).
CensusResult RunCensus(const content::PackFile::Entry& e, const std::string& name, const std::string& kind);
// "course" (XX_l1), "arena" (XXa), else the file name without extension.
std::string PackKind(const std::string& fileName);

// "CG_l1.xpc 4/0: 25,247 + 773 slots, covered 1,234 (4.8 %) ...", one line.
std::string CensusSummaryLine(const CensusResult& r);

} } }
