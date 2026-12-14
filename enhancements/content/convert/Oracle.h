// The validation oracle of the PSP -> PC course converter (content/README.md): a PSP L1 course
// converted to PC is compared with the player's PC L1 pack of the same course. Runs on the
// player's machine (pmr_content course-oracle); nothing of it needs game data in the tests.
//
//   models     per model name in both packs: LOD and mesh structure, then per mesh the triangles
//              (unordered; vertices within the PSP quantisation step, same winding), UVs, normals,
//              colours and skinning bones of the matched triangles
//   collision  the level's collision grid (level header +0xA0): dimensions, cells, BSP nodes
//   objects    the data sections' pointer graphs walked in parallel from the root (the method of
//              FORMATS.md, "Inside the data section"): objects paired, identical
//   textures   names in both; sounds: count, rates, sample correlation
#pragma once

#include "content/Pack.h"

#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

struct OracleReport
{
    // container
    unsigned entriesConverted = 0, entriesPc = 0;
    bool entriesMatch = false;
    // models
    unsigned modelsConverted = 0, modelsPc = 0, modelsBoth = 0, modelStructureDiffers = 0;
    unsigned meshesCompared = 0, meshesExact = 0;     // exact: every triangle matched, same winding
    unsigned meshesTriangleCountDiffers = 0, meshesUnpaired = 0, meshesSkinned = 0, meshHeaderDiffers = 0;
    uint64_t trisPc = 0, trisConverted = 0, trisMatched = 0, trisReversed = 0;
    double uvMaxError = 0, normalMinDot = 1;
    uint64_t uvShiftedTris = 0, uvOver = 0, normalOver = 0, colorOver = 0, boneMismatch = 0, attrCompared = 0;
    // collision
    unsigned gridConverted[3] = { 0, 0, 0 }, gridPc[3] = { 0, 0, 0 };
    unsigned cellsCompared = 0, cellsIdentical = 0;
    uint64_t nodesConverted = 0, nodesPc = 0;
    // pointer graph
    unsigned objectsConverted = 0, objectsPc = 0, objectsPaired = 0, objectsIdentical = 0;
    // textures / sounds
    unsigned texConverted = 0, texPc = 0, texBoth = 0;
    unsigned soundsConverted = 0, soundsPc = 0, soundRatesEqual = 0;
    double soundMeanCorrelation = 0;
    std::vector<std::string> notes;   // the worst meshes, structure differences
};

// Structural check of a PC pack (what the PC loader and renderer rely on): relocations and
// pointer fixups inside the data section, every relocated pointer inside it, model records of
// version 0x601 whose meshes, vertex arrays and draws are in range, texture and sound descriptors
// in range. Calibrated on the retail PC packs (all pass).
bool CheckPcPack(const PackFile& pack, std::vector<std::string>* problems = nullptr);

// `converted` and `pc` are PC packs; entry group 4 (the level) is compared, the others by
// directory only.
bool CompareCourses(const PackFile& converted, const PackFile& pc, OracleReport& out, std::string* error = nullptr);

std::string FormatOracleReport(const OracleReport& r);

} } }
