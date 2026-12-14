// The progression pack (mcp): the PSP's mcp.xpp -> a PC mcp.xpc (content/README.md).
//
// The progression pack holds the game's sequence records (boot, cups, single race, time trial,
// letter hunt, clockbuster, battle, attract) as engine structures that reference the packs to load
// by name ("CG_L1", "Intrface", "Autosave", ...). PSP and PC share the container and the record
// layout (32-bit LE, data-relative pointers), so the container conversion of the course converter
// (content/convert/Course.h) is the whole conversion; nothing is decoded. Compared on the retail
// files (PSP EU v1.03 / PC): the PSP's referenced pack names are the PC's in the same order plus
// Subterranean Speedway (SS_L1 as the Classic Cup's fourth race, in the Rally Cup between LL and KK,
// and in the single-race / time-trial / letter-hunt lists; SS_L2 in the clockbuster list); the PSP's
// boot sequence has one interface record fewer.
//
// The enhanced build loads the converted pack in place of the PC's mcp.xpc only when Subterranean
// Speedway is installed too (game/Content.h: PspProgression and SubterraneanSpeedway Ready;
// hooks/17-definitive-content.patch, content-path).
#pragma once

#include "content/Pack.h"

#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

// The pack names a progression pack references, in data order: the NUL-terminated strings that a
// relocated pointer of the data section points at and that look like a pack name (letters, digits,
// '_', at most 31 characters).
std::vector<std::string> ProgressionPackNames(const PackFile& pack);

// The converted PSP progression is usable on the PC: one progression entry, every pack it names is
// a PC pack name (from the player's PC mcp.xpc, when given) or a Subterranean Speedway pack, and it
// names SS_L1. `pcMcp` may be null (no PC progression to compare with: only the SS check).
bool CheckPspProgression(const PackFile& converted, const PackFile* pcMcp, std::vector<std::string>* problems);

// mcp.xpp -> mcp.xpc (container conversion + CheckPspProgression against <pcDir>/mcp.xpc).
bool ConvertProgressionFile(const std::string& pspPath, const std::string& outPath, const std::string& pcDir,
                            std::string* error);

} } }
