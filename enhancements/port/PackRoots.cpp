#include "port/PackRoots.h"

#include "port/PackCensus.h"
#include "port/PackSchema.h"
#include "port/PackSchema_Course.h"
#include "port/PackSchema_Script.h"
#include "port/PackTranslate.h"

#include <cctype>
#include <cstring>


namespace pmr { namespace enh { namespace port {

namespace {

// One line per pack kind whose data + 0 has a known record type.
constexpr PackRootRule kRules[] = {
    { "", -2, -1 },     // (placeholder: no rule matches group -2)
    { "course", 4, kRec_WorldData },    // the level
    { "arena", 4, kRec_WorldData },
    { "Award", 4, kRec_WorldData },     // the award ceremony's scene is a level too (collision grid in polygon mode)
    { "Kart", 0, kRec_DataPackScriptTable_Kart },           // the karts' scripts (Script_PMR_Kart)
    { "Intrface", 1, kRec_DataPackScriptTable_Interface },  // the front end's interfaces (Script_Interface)
    { "Autosave", 1, kRec_DataPackScriptTable_Interface },
    { "loading", 1, kRec_DataPackScriptTable_Interface },
    { "mcp", 3, kRec_DataPackScriptTable_MCP },     // the game script (Script_MCP, GetMCP)
    { "course", 3, kRec_DataPackScriptTable_MCP },  // a level's own (all but empty) game script
    { "arena", 3, kRec_DataPackScriptTable_MCP },
    { "Award", 3, kRec_DataPackScriptTable_MCP },
};

// The game opens packs by names in any case ("KART.XPC"); the rules match without case.
bool SameName(const std::string& a, const char* b)
{
    size_t n = strlen(b);
    if (a.size() != n)
        return false;
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return false;
    return true;
}

} // namespace

const PackRootRule* FindRootRule(const std::string& kind, uint32_t group)
{
    for (const PackRootRule& r : kRules)
        if (r.group != -2 && SameName(kind, r.kind) && (r.group < 0 || (uint32_t)r.group == group))
            return &r;
    return nullptr;
}

PackRoots RootsOf(const content::PackFile::Entry& e, const std::string& fileName)
{
    PackRoots r;
    r.texCount = e.H(5);
    r.texTable = e.H(6);
    r.resCount = e.H(12);
    r.resTable = e.H(15);
    std::string base = fileName.substr(fileName.find_last_of("/\\") == std::string::npos ? 0
                                                                                 : fileName.find_last_of("/\\") + 1);
    if (base.find('.') == std::string::npos)
        base += ".xpc";
    if (!e.data.empty()) {
        if (const PackRootRule* rule = FindRootRule(PackKind(base), e.group)) {
            r.dataType = rule->rootType;
            r.dataTypeFromRule = true;
        } else if (IsScriptTableRoot(e))
            r.dataType = kRec_ScriptTable;
        else
            r.dataType = CourseRootRecord(e);   // a level by its shape (WorldData), else -1
    }
    r.models = ScanModelRecords(e);
    return r;
}

} } }
