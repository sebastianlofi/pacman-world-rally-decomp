// PSP -> PC model conversion (layouts in content/FORMATS.md, "Models").
//
// A model record (".gx") is {u16 version, u16 LOD count, lists*, name*, LOD distances*, bounds};
// `lists` holds one {u32 mesh count, mesh**} per LOD. A mesh is a 0x38-byte material block M
// (render flags, ShaderTarget at M+0x18, texture slot M+0x28) followed by the shape:
//
//   PC  (version 0x601, ShapeVersion 0x004B4980): M+0x38 vertex count, +0x3C attribute mask
//       (1 positions, 2 normals, 4 colours, 8 UVs, 0x10 skinned), +0x40 1 = skinned,
//       +0x44 / 48 / 4C / 50 positions (float3) / colours (RGBA8) / normals (float3) / UVs
//       (float2), +0x54 one bone index per vertex (skinned), +0x58 draw count, +0x5C draws
//       {u32 triangles, u32 first vertex, u32 bones, u16* bone list}: unindexed triangle lists
//       (glDrawArrays, ShaderManager_GL::_SetArrays 0x004C0830 / _DrawPrim 0x004C0900;
//       CPU skinning with one bone per vertex, _Draw_Skin 0x004C11D0). Header 0x60 bytes.
//   PSP (version 0x602, ShaderManager_PSP::ShapeVersion 0x000EA2D8): M+0x38 the PC vertex count
//       (kept from the source art), +0x3C batch count, +0x40 attribute flags, +0x44 GE vertex
//       type, +0x4C position scale (float3), +0x58 UV scale (float2), +0x64 batches of 0x24
//       bytes {u32 bones, u16 bone[8], u32 vertex count @0x14, u32 extra vtype bits @0x18,
//       u32 primitive @0x1C (3 triangles, 4 strip), vertices* @0x20}
//       (ShaderManager_PSP::RenderGeometry 0x000E85D4: hardware skinning with up to 8 weights).
//   Shadow meshes (M+0x00 = 2): PC a shadow-volume triangle list with face normals; PSP edge /
//       end-cap data (ShapeShadowEdgeData_PSP). Taken from the player's PC packs by model name.
//
// The conversion rewrites each mesh in place: the record and the material block stay where they
// are (texture fixups and shader links keep pointing at them), the PC header replaces M+0x38..0x60
// and the float arrays are appended to the data section with new relocations. The PSP vertex data
// stays behind unused.
#pragma once

#include "content/Pack.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

const uint16_t kShapeVersionPc = 0x601;
const uint16_t kShapeVersionPsp = 0x602;

// Mesh kinds (both versions).
enum class MeshKind { None, Empty, Normal, Skinned, Shadow };
const char* MeshKindName(MeshKind k);

struct ModelRecord
{
    uint32_t offset = 0;
    uint16_t version = 0;
    std::string name;                               // "FunhouseBigclown.gx"
    std::vector<std::vector<uint32_t>> lods;        // mesh (material block) offsets; 0 = no mesh
};

// Relocated (local pointer) words of an entry: relocations and local pointer fixups.
class PointerSet
{
public:
    explicit PointerSet(const PackFile::Entry& e);
    bool Has(uint32_t off) const;
private:
    std::vector<uint32_t> m_sorted;
};

std::vector<ModelRecord> FindModels(const PackFile& pack, const PackFile::Entry& e, uint16_t version);

// A mesh in PC form (decoded from the PSP or read from a PC pack).
struct PcDraw
{
    uint32_t tris = 0, first = 0;
    std::vector<uint16_t> bones;     // skinned: the bones the draw uses
};
struct PcMesh
{
    MeshKind kind = MeshKind::None;
    uint32_t mType = 0;              // M+0x00 (0 normal, 1 skinned, 2 shadow)
    uint32_t mask = 0;               // attribute mask
    uint32_t vertices = 0;
    std::vector<float> pos, normal, uv;
    Bytes color, bone;
    std::vector<PcDraw> draws;
    std::string material;            // MaterialKey of its block (pairs PC and PSP meshes)
    uint32_t pspSourceVertices = 0;  // PSP M+0x38
    float quantStep = 0;             // decoded from 16-bit positions: largest dequantisation step
};

const uint32_t kMaskPos = 1, kMaskNormal = 2, kMaskColor = 4, kMaskUv = 8, kMaskSkin = 0x10;

// The material block's identity, the same on both versions: M+0x04..0x38 with the texture slot's
// low half only (the PC tool left 0xCCCC in its high half). The meshes of a model are not in the
// same order on the PC and the PSP; this pairs them.
std::string MaterialKey(const PackFile& pack, const PackFile::Entry& e, uint32_t m);

bool ReadPcMesh(const PackFile& pack, const PackFile::Entry& e, uint32_t m, PcMesh& out, std::string* error = nullptr);
bool DecodePspMesh(const PackFile& pack, const PackFile::Entry& e, uint32_t m, PcMesh& out, std::string* error = nullptr);
MeshKind PspMeshKind(const PackFile& pack, const PackFile::Entry& e, uint32_t m);
// Writes `mesh` over the shape of material block `m` (header M+0x38..0x60, arrays appended).
bool WritePcMesh(const PackFile& pack, PackFile::Entry& e, uint32_t m, const PcMesh& mesh, std::string* error = nullptr);

// PC meshes by model name, from the player's PC packs (principle 4: original PC data preferred).
class ModelLibrary
{
public:
    typedef std::vector<std::vector<PcMesh>> Model;   // LOD x mesh
    // Adds the models of a PC pack whose names are in `wanted` (all if null). First one wins.
    void AddPcPack(const PackFile& pc, const std::set<std::string>* wanted = nullptr);
    const Model* Find(const std::string& name) const;
    size_t Size() const { return m_models.size(); }
private:
    std::map<std::string, Model> m_models;
};

struct ModelOptions
{
    const ModelLibrary* preferPc = nullptr;   // take PC meshes by name (shadow meshes need it)
    bool pcShadowsOnly = false;               // with preferPc: take only shadow meshes from it (oracle)
};

struct ModelReport
{
    unsigned models = 0, meshes = 0;
    unsigned decoded = 0, fromPc = 0, empty = 0, skinned = 0;
    unsigned shadowFromPc = 0, shadowDropped = 0, failed = 0;
    uint64_t pspVertices = 0, pcVertices = 0;
    std::vector<std::string> problems;
};

// Converts every PSP model record of an entry in place (the entry is already in the PC
// container, ConvertPackTexturesToPc). Meshes that cannot be converted become empty meshes
// (reported), so the pack stays loadable.
bool ConvertModelsToPc(const PackFile& pack, PackFile::Entry& e, const ModelOptions& opt, ModelReport* report = nullptr,
                       std::string* error = nullptr);

// Model names of an entry (for building a ModelLibrary of only what a PSP pack needs).
std::set<std::string> ModelNames(const PackFile& pack, const PackFile::Entry& e, uint16_t version);

} } }
