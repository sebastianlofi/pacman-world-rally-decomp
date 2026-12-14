// Tests for the script records of the 64-bit pack loading (port/PackSchema_Script, PackCensus, PackTranslate's
// cross-pack resolver) on a synthetic interface pack entry: a script table with one Script_Interface, a variable
// whose payload type depends on its kind, two elements (one whose data type depends on its kind, one of a kind
// without a type), a pointer-or-value member holding a value and a cross-pack pointer fixup. No game data.
// Real packs: `pmr_pack_census census|translate <PC folder>`, `pmr_pack_load <PC folder>`.
#include "port/PackCensus.h"
#include "port/PackRoots.h"
#include "port/PackSchema.h"
#include "port/PackSchema_Script.h"
#include "port/PackTranslate.h"

#include <cstdio>
#include <cstring>

#include "pmr/DataPack.h"
#include "pmr/PackRecords.h"

using namespace pmr::enh;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

namespace {

void Put32(content::Bytes& d, uint32_t o, uint32_t v) { content::PutLe32(d.data() + o, v); }

const uint32_t kCrossRef = 0x00010002;  // pack id 1 (the entry's first slot), word 2 of its data

// data + 0: DataPackScriptTable {1, 0x10}; 0x10: {value 0x20, key 7}; 0x20: Script_Interface (0x4C) with variables
// 0x80, name 0xE0, two elements at 0x100; variable at 0xA0 (kind 1: payload = Script_CodeQuery 0x1C0, args 0x1D0);
// element 0 kind 6 (Script_Ele_Interface at 0x1E0, its interface a cross-pack fixup), element 1 kind 4 (untyped
// data at 0x200).
content::PackFile::Entry MakeEntry()
{
    content::PackFile::Entry e;
    e.group = 1;
    e.header.assign(0x1E, 0);
    content::Bytes& d = e.data;
    d.assign(0x240, 0);
    Put32(d, 0x00, 1); Put32(d, 0x04, 0x10);
    Put32(d, 0x10, 0x20); Put32(d, 0x14, 7);
    // Script_Interface at 0x20.
    Put32(d, 0x20 + 0x04, 0x80);
    // m_24 / m_28 / m_34: Script_Sound_Sequence pointers (state sounds), none here.
    Put32(d, 0x20 + 0x38, 0xE0);
    Put32(d, 0x20 + 0x44, 2); Put32(d, 0x20 + 0x48, 0x100);
    Put32(d, 0x80, 1); Put32(d, 0x84, 0xA0);
    // Script_Variable at 0xA0: name 0xF8, kind 1, payload 0x1C0.
    Put32(d, 0xA0, 0xF8); d[0xA4] = 1; Put32(d, 0xA8, 42); Put32(d, 0xAC, 0x1C0);
    Put32(d, 0xE0, 0xF0); Put32(d, 0xE4, 3);
    memcpy(d.data() + 0xF0, "menu", 5);
    memcpy(d.data() + 0xF8, "v", 2);
    Put32(d, 0x1C0, 0x258); Put32(d, 0x1C4, 0x1D0);
    d[0x1D0] = 1; Put32(d, 0x1D4, 9); Put32(d, 0x1D8, 10);
    // Elements at 0x100 (0x64 each).
    d[0x100 + 0x13] = 6; Put32(d, 0x100 + 0x18, 0x1E0);
    d[0x164 + 0x13] = 4; Put32(d, 0x164 + 0x18, 0x200);
    Put32(d, 0x1E0, 0);                     // m_interface: the cross-pack fixup writes it
    Put32(d, 0x1E8, 5);
    Put32(d, 0x200, 0xABCD);
    e.header[0] = 0x240;
    e.relocs = {0x04, 0x10, 0x24, 0x58, 0x68, 0x84, 0xA0, 0xAC, 0xE0, 0x118, 0x17C, 0x1C4};
    e.ptrFixups = {{0x1E0, kCrossRef}};
    return e;
}

void TestSchema()
{
    int ids[1024];
    int n = port::PackRecordIds(ids, 1024);
    int script = 0;
    for (int i = 0; i < n; i++) {
        if (ids[i] < port::kRec_ScriptBase || ids[i] >= port::kRec_ScriptEnd)
            continue;
        script++;
        const port::PackRecordType& t = port::PackRecord(ids[i]);
        CHECK(t.fieldCount > 0);
        if (sizeof(void*) == 4)
            CHECK(t.nativeSize == t.fileSize);
    }
    CHECK(script == port::kRec_ScriptEnd - port::kRec_ScriptBase);
    CHECK(port::PackRecord(port::kRec_Script_Interface).fileSize == 0x4C);
    CHECK(port::PackRecord(port::kRec_Script_PMR_Kart).fileSize == 0xF0);
    const port::PackField* f = port::FieldAt(port::kRec_Script_Elements, 0x18);
    CHECK(f && f->select && f->kind == port::FieldKind::Ptr);
    CHECK(port::FindRootRule("Intrface", 1) && port::FindRootRule("Intrface", 1)->rootType ==
                                                   port::kRec_DataPackScriptTable_Interface);
    CHECK(port::FindRootRule("KART", 0) && port::FindRootRule("KART", 0)->rootType == port::kRec_DataPackScriptTable_Kart);
    CHECK(port::FindRootRule("Intrface", 3) == nullptr);
}

void TestCensus(const content::PackFile::Entry& e)
{
    port::CensusResult r = port::RunCensus(e, "test 1/0", "Intrface");
    CHECK(r.errors == 0);
    CHECK(r.slots == 13);
    CHECK(r.crossSlots == 1);
    CHECK(r.covered == 13);
    CHECK(r.missingMember == 0);
    CHECK(r.recordsByType["Script_Interface"] == 1);
    CHECK(r.recordsByType["Script_CodeQuery"] == 1);
    CHECK(r.recordsByType["Script_Ele_Interface"] == 1);
    for (auto& s : r.errorSamples)
        std::printf("  census error: %s\n", s.c_str());
}

void TestTranslate(const content::PackFile::Entry& e, bool resolver)
{
    static int sentinel;
    uint32_t calls = 0, gotId = 0, gotIndex = 0;
    int gotType = -2;
    port::PackTranslator t(e);
    if (resolver)
        t.SetCrossResolver([&](uint32_t id, uint32_t index, int type) -> void* {
            calls++;
            gotId = id;
            gotIndex = index;
            gotType = type;
            return &sentinel;
        });
    int rootType = port::RootsOf(e, "Intrface.xpc").dataType;
    CHECK(rootType == port::kRec_DataPackScriptTable_Interface);
    t.TranslateKnownRoots(rootType);
    auto* root = (DataPackScriptTable_Interface*)t.Get(rootType, 0);
    CHECK(root && root->m_count == 1);
    if (!root)
        return;
    Script_Interface* si = root->m_entries[0].m_value;
    CHECK(root->m_entries[0].m_key == 7);
    CHECK(si && si->m_elementCount == 2);
    if (!si)
        return;
    CHECK(si->m_24 == nullptr && si->m_28 == nullptr && si->m_34 == nullptr);
    CHECK(si->m_name && strcmp(si->m_name->m_name, "menu") == 0 && si->m_name->m_id == 3);
    CHECK(si->m_variables && si->m_variables->m_count == 1);
    const Script_Variable& v = si->m_variables->m_variables[0];
    CHECK(strcmp(v.m_name, "v") == 0 && v.m_kind == 1 && v.m_default == 42);
    auto* q = (const Script_CodeQuery*)v.m_payload;
    CHECK(q && q->m_code == 0x258 && q->m_args && q->m_args->m_aIsVar == 1 && q->m_args->m_a == 9 && q->m_args->m_b == 10);
    CHECK(si->m_elements[0].m_kind == 6);
    auto* ei = (const Script_Ele_Interface*)si->m_elements[0].m_data;
    CHECK(ei && ei->m_count == 5);
    if (ei)
        CHECK(ei->m_interface == (resolver ? (Script_Interface*)(void*)&sentinel : nullptr));
    // Kind 4 has no record type (InterfaceObject::SetState reads no data for it): the pointer goes into the data block.
    CHECK(si->m_elements[1].m_data == (void*)(t.Data() + 0x200));
    if (resolver) {
        CHECK(calls == 1 && gotId == 1 && gotIndex == 2 && gotType == port::kRec_Script_Interface);
    }
    // RootTarget: word 1 (relocated) as the typed record, word 0 (a count) left to the caller.
    CHECK(t.RootTarget(1, port::kRec_DataPackScript_Interface) == (void*)&root->m_entries[0]);
    CHECK(t.RootTarget(1, -1) == (void*)&root->m_entries[0]);
    CHECK(t.RootTarget(0, -1) == (void*)-1);
    port::TranslateStats st;
    t.Verify(st);
    CHECK(st.mismatches == 0);
    CHECK(st.crossSlots == 1);
    CHECK(st.crossResolved == (resolver ? 1u : 0u));
    for (auto& s : st.samples)
        std::printf("  translate: %s\n", s.c_str());
}

} // namespace

int main()
{
    TestSchema();
    content::PackFile::Entry e = MakeEntry();
    TestCensus(e);
    TestTranslate(e, true);
    TestTranslate(e, false);
    std::printf("pmr_enh_port_script_tests (pointer size %u): %d checks, %d failed\n", (unsigned)sizeof(void*), g_checks,
                g_failed);
    return g_failed ? 1 : 0;
}
