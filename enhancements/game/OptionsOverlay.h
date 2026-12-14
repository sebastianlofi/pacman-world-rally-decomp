// Enhancement pages in the game's own Options menu: substituting interface pages at creation.
//
// Hook interface-overlay (enhancements/hooks/10-options-overlay.patch): at the top of the slot set-up
// in InterfaceManager_Process::CreateInterface (PSP name, PC 0x004577E0), the Script_Interface the
// game asked for goes through OverlayInterface(); a registered replacement is created instead. That
// covers pages opened from menus, pages chained by the timer (MoveInterface's next script) and
// per-player pages alike, because they all go through CreateInterface.
//
// Building a page (record views in game/InterfaceRecords.h): PageClone copies a page's header,
// variable table and code-variable payloads into memory it owns and re-targets the copies to the
// enhancement code variables (0xE000-0xE0FF, game/OptionsMenu.h), with the value bounds of each
// option. The element records, fonts, sounds and textures stay shared with the original page, so
// the copy is drawn, animated and navigated exactly like it. The copy is never written to the
// pack file.
//
// IsAudioOptionsPage() finds the audio options page by its code variables (0xCF / 0xD0 volumes), which does
// not depend on names or addresses. The pages themselves are built in game/OptionsPages.h.
#pragma once

#include "game/InterfaceRecords.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace pmr { namespace enh {

namespace iface {

// True if one of the page's variables is a code variable with this code.
bool QueriesCode(const ScriptInterface* page, uint32_t code);
// The audio options page: its two volume sliders are code variables 0xCF and 0xD0.
bool IsAudioOptionsPage(const ScriptInterface* page);
// A page with at least one selectable element (a menu; game/PadJoin.h MenuTracker).
bool HasSelectableElement(const ScriptInterface* page);
// Number of code variables on a page and their codes (up to `max`).
int CodeVariables(const ScriptInterface* page, uint32_t* codes, int max);

// A copy of a page with its own variable table.
class PageClone
{
public:
    explicit PageClone(const ScriptInterface* original);
    PageClone(const PageClone&) = delete;              // the copies point into this object
    PageClone& operator=(const PageClone&) = delete;
    const ScriptInterface* Script() const { return &m_script; }
    const ScriptInterface* Original() const { return m_original; }

    // Points every code variable that uses `from` to `to` and gives it the value range
    // 0..valueCount-1 (selectors) with optional wrap-around. Returns the number of variables changed.
    int Retarget(uint32_t from, uint32_t to, int valueCount, bool wrap);
    // Makes every variable that uses code `code` re-read each refresh (VarDef::dynamic), so a value that follows
    // another selector (a list that follows another selector) is shown at once.
    int SetDynamic(uint32_t code);

private:
    const ScriptInterface* m_original;
    ScriptInterface m_script;
    VarTable m_vars;
    std::vector<VarDef> m_defs;
    std::vector<CodeQuery> m_queries;
    std::vector<CodeArgs> m_args;
};

} // namespace iface

// Registry the hook consults: original page -> page to create instead.
void RegisterInterfaceOverlay(const void* original, const void* replacement);
void ClearInterfaceOverlays();
const void* OverlayFor(const void* original);   // `original` itself when nothing is registered
// Drops every overlay whose original page `released(original, ctx)` says is going away. An original page is a record of
// a loaded pack: once that pack is released its address can be taken by a record of a pack loaded later (a race's
// interface page took the address of the character select's face grid page in a cup and was created as the grid's
// copy), so the 64-bit loader calls this for a pack before its records are freed (port/DataPackLoad64.cpp). The
// copies stay where they are; their owners see the dropped registration and build them again for the new page.
void DropInterfaceOverlays(bool (*released)(const void* original, void* ctx), void* ctx);

} }
