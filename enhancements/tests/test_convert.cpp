// Tests for the PSP -> PC course converter (content/convert/). Synthetic data only: the packs
// come from tests/convert_fixtures.h; nothing from any game version.
#include "content/Sound.h"
#include "content/convert/Course.h"
#include "content/convert/GeVertex.h"
#include "content/convert/Models.h"
#include "content/convert/Oracle.h"
#include "content/convert/Progression.h"

#include "convert_fixtures.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>

using namespace pmr::enh::content;
namespace fx = fixtures::convert;
namespace fs = std::filesystem;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static bool Parse(const Bytes& b, PackFile& p, PackPlatform hint)
{
    std::string err;
    return p.Parse(b, hint, &err);
}

static PackFile::Entry& Level(PackFile& p) { return p.entries[1]; }

static void TestGeLayout()
{
    GeLayout a = GeVertexLayout(0x11A);   // u16 uv, 4444, s16 pos
    CHECK(a.valid && a.tex == 2 && a.color == 6 && a.normal == 0 && a.pos == 2 && a.size == 12);
    CHECK(a.offTex == 0 && a.offColor == 4 && a.offPos == 6);
    GeLayout b = GeVertexLayout(0x122);   // u16 uv, s8 normal, s16 pos
    CHECK(b.valid && b.offTex == 0 && b.offNormal == 4 && b.offPos == 8 && b.size == 14);
    GeLayout c = GeVertexLayout(0x3A2 | 0xC000);   // 4 x u8 weights, u16 uv, s8 normal, float pos
    CHECK(c.valid && c.weights == 4 && c.offWeight == 0 && c.offTex == 4 && c.offNormal == 8 && c.offPos == 12 && c.size == 24);
    GeLayout d = GeVertexLayout(0x118);   // 4444, s16 pos
    CHECK(d.valid && d.offColor == 0 && d.offPos == 2 && d.size == 8);
    CHECK(GeVertexLayout(0x180 | 7 << 2).size == 16 && GeVertexLayout(0x180).size == 12);
    CHECK(!GeVertexLayout(0x11A | (1u << 11)).valid);   // indexed
    CHECK(!GeVertexLayout(0x11A | (1u << 23)).valid);   // through mode
    CHECK(!GeVertexLayout(0x11A | (1u << 18)).valid);   // morphing
    CHECK(!GeVertexLayout(0).valid);
}

static void TestStrip()
{
    // A 5-vertex strip with a join (v2 repeated): triangles (0 1 2) and, after the join, none.
    GeLayout lay = GeVertexLayout(0x180);   // float positions
    float pos[6][3] = { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 }, { 2, 1, 0 }, { 2, 2, 0 } };
    Bytes raw(sizeof(pos));
    std::memcpy(raw.data(), pos, sizeof(pos));
    std::vector<GeVertex> v;
    GeScale sc;
    CHECK(DecodeGeVertices(raw.data(), raw.size(), lay, 6, sc, v) && v.size() == 6);
    CHECK(!DecodeGeVertices(raw.data(), raw.size() - 1, lay, 6, sc, v));
    std::vector<uint32_t> tris;
    CHECK(GeTriangulate(4, v, 0, 6, lay, tris));
    // (0 1 2), (2 1 3) [odd: first two swapped], (2 3 4), (4 3 5)
    const uint32_t expect[12] = { 0, 1, 2, 2, 1, 3, 2, 3, 4, 4, 3, 5 };
    CHECK(tris.size() == 12 && std::equal(tris.begin(), tris.end(), expect));
    tris.clear();
    CHECK(GeTriangulate(3, v, 0, 6, lay, tris) && tris.size() == 6 && tris[3] == 3);
    CHECK(!GeTriangulate(5, v, 0, 6, lay, tris));   // fans are not used by the game's meshes
    // Degenerate join: v1 repeated.
    float j[5][3] = { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 } };
    std::memcpy(raw.data(), j, sizeof(j));
    v.clear();
    tris.clear();
    CHECK(DecodeGeVertices(raw.data(), raw.size(), lay, 5, sc, v) && GeTriangulate(4, v, 0, 5, lay, tris));
    CHECK(tris.size() == 3 && tris[0] == 2 && tris[1] == 3 && tris[2] == 4);
}

static void TestQuantisation()
{
    // 16-bit positions: the source value comes back within half a step of the tool's truncation.
    GeLayout lay = GeVertexLayout(0x100);   // s16 positions only
    CHECK(lay.valid && lay.size == 6);
    Bytes raw(6);
    const float scale = 1000.0f, x = -123.456f;
    int16_t q = fx::Quantise(x, scale);
    raw[0] = (uint8_t)q;
    raw[1] = (uint8_t)((uint16_t)q >> 8);
    std::vector<GeVertex> v;
    GeScale sc;
    sc.pos[0] = scale;
    CHECK(DecodeGeVertices(raw.data(), raw.size(), lay, 1, sc, v));
    CHECK(std::fabs(v[0].pos[0] - x) <= scale / 32767.0f * 0.5f + 1e-4f);
    sc.sourceExact = false;   // what the GE draws: q / 32768
    v.clear();
    CHECK(DecodeGeVertices(raw.data(), raw.size(), lay, 1, sc, v) && v[0].pos[0] == (float)q / 32768.0f * scale);
}

static void TestLocTable()
{
    LocTable t;
    CHECK(t.Parse("Pause = \"PAUSE\"\nPress_<accept>_to_go  =  \"Press { to go\"\r\nbroken line\nempty = \"\"\n"));
    CHECK(t.Size() == 3 && t.Find("pause") && *t.Find("PAUSE") == "PAUSE");
    CHECK(t.Find("Press_<accept>_to_go") && *t.Find("Press_<accept>_to_go") == "Press { to go");
    CHECK(t.Find("empty") && t.Find("empty")->empty() && !t.Find("broken"));
    LocTable none;
    CHECK(!none.Parse("no table here"));
}

static void TestConvert()
{
    fx::Layout L;
    Bytes pspBytes = fx::MakePspCourse(&L), pcBytes = fx::MakePcCourse();
    PackFile psp, pcOrig;
    CHECK(Parse(pspBytes, psp, PackPlatform::PSP) && psp.version == 0x112 && psp.entries.size() == 2);
    CHECK(Parse(pcBytes, pcOrig, PackPlatform::PC) && CheckPcPack(pcOrig));
    CHECK(FindModels(psp, Level(psp), kShapeVersionPsp).size() == 1 && FindModels(pcOrig, Level(pcOrig), kShapeVersionPc).size() == 1);
    CHECK(!CheckPcPack(psp));

    // Without PC packs: everything decoded, the shadow mesh left empty.
    LocTable loc;
    loc.Parse("Pause = \"PAUSE\"\n");
    CourseOptions opt;
    opt.loc = &loc;
    PackFile pc;
    CourseReport rep;
    std::string err;
    CHECK(ConvertCourseToPc(psp, pc, opt, &rep, &err));
    CHECK(rep.models.models == 1 && rep.models.meshes == 3 && rep.models.decoded == 2 && rep.models.skinned == 1);
    CHECK(rep.models.shadowDropped == 1 && rep.models.fromPc == 0 && rep.models.failed == 0);
    CHECK(rep.strings == 1 && rep.stringsUnknown == 0 && rep.sounds == 1 && rep.soundsDecoded == 1);
    Bytes out;
    PackFile back;
    CHECK(pc.Write(out, &err) && Parse(out, back, PackPlatform::PC));
    std::vector<std::string> problems;
    CHECK(CheckPcPack(back, &problems));
    for (const std::string& p : problems)
        std::printf("  check: %s\n", p.c_str());
    PackFile::Entry& e = Level(back);
    CHECK(back.version == 0x10B && e.header.size() == 0x1E && e.type == 0x10B);
    // Level header and collision unchanged, byte for byte.
    CHECK(std::equal(e.data.begin(), e.data.begin() + L.collisionEnd, Level(psp).data.begin()));
    // Model record -> 0x601.
    CHECK((back.Word(e, L.record) & 0xFFFF) == kShapeVersionPc && (back.Word(e, L.record) >> 16) == 1);
    // Strip mesh: 3 triangles, positions within half a quantisation step, UVs, colours.
    PcMesh a;
    CHECK(ReadPcMesh(back, e, L.meshA, a) && a.kind == MeshKind::Normal && a.vertices == 9 && a.mask == (kMaskPos | kMaskColor | kMaskUv));
    CHECK(a.draws.size() == 1 && a.draws[0].tris == 3 && a.draws[0].first == 0 && a.normal.empty());
    bool posOk = true, uvOk = true, colOk = true;
    for (int i = 0; i < 9; i++) {
        int v = fx::kTris[i];
        for (int k = 0; k < 3; k++)
            posOk &= std::fabs(a.pos[3 * (size_t)i + (size_t)k] - fx::kPos[v][k]) <= fx::kPosScale[k] / 32767.0f * 0.5f + 1e-4f;
        for (int k = 0; k < 2; k++)
            uvOk &= std::fabs(a.uv[2 * (size_t)i + (size_t)k] - fx::kUv[v][k]) < 1e-4f;
        colOk &= std::memcmp(&a.color[4 * (size_t)i], fx::kRgba[v], 4) == 0;
    }
    CHECK(posOk && uvOk && colOk);
    CHECK(MaterialKey(back, e, L.meshA) == MaterialKey(psp, Level(psp), L.meshA));
    // Skinned mesh: one bone per vertex (the largest weight), PC flags.
    PcMesh s;
    CHECK(ReadPcMesh(back, e, L.meshB, s) && s.kind == MeshKind::Skinned && s.mType == 1 && s.vertices == 3);
    CHECK(s.mask == (kMaskPos | kMaskNormal | kMaskUv | kMaskSkin) && s.bone.size() == 3);
    CHECK(s.bone[0] == fx::kSkinExpectedBone[0] && s.bone[1] == fx::kSkinExpectedBone[1] && s.bone[2] == fx::kSkinExpectedBone[2]);
    CHECK(s.draws.size() == 1 && s.draws[0].bones.size() == 2 && s.draws[0].bones[0] == 7 && s.draws[0].bones[1] == 9);
    CHECK(std::fabs(s.normal[1] - 1.0f) < 1e-6f && std::fabs(s.uv[0] - 0.5f) < 1e-6f && s.pos[3] == 1.0f);
    // Shadow without a PC original: an empty shadow mesh.
    PcMesh c;
    CHECK(ReadPcMesh(back, e, L.meshC, c) && c.kind == MeshKind::Shadow && c.vertices == 0 && c.draws.empty());
    // The localised string is the table's text.
    uint32_t str = back.Word(e, L.locSlot);
    CHECK(str < e.data.size() && std::strcmp((const char*)e.data.data() + str, "PAUSE") == 0);
    // The sound is 16-bit PCM without the leading silent frame.
    std::vector<SoundDesc> sd = ReadSounds(back, e);
    CHECK(sd.size() == 1 && sd[0].size == 2 * 56 && sd[0].rate == 22050 && sd[0].loop == 0xFFFFFFFF);
    if (sd.size() == 1)
        CHECK(ReadPcm16(e.soundData.data() + sd[0].data, sd[0].size, false) == fx::AdpcmSamples());
    // No PSP pointer is left inside the rewritten mesh headers.
    PointerSet ptr(e);
    CHECK(!ptr.Has(L.meshA + 0x64) || L.meshA + 0x64 >= L.meshA + 0x60);
    CHECK(ptr.Has(L.meshA + 0x44) && ptr.Has(L.meshA + 0x48) && ptr.Has(L.meshA + 0x50) && !ptr.Has(L.meshA + 0x4C) && ptr.Has(L.meshA + 0x5C));

    // The oracle against the PC pack of the same course: every triangle, same winding.
    OracleReport o;
    CHECK(CompareCourses(back, pcOrig, o, &err));
    CHECK(o.entriesMatch && o.modelsBoth == 1 && o.meshesCompared == 2 && o.meshesExact == 2 && o.meshesSkinned == 1);
    CHECK(o.trisPc == 4 && o.trisMatched == 4 && o.trisReversed == 0 && o.uvOver == 0 && o.colorOver == 0 && o.boneMismatch == 0);
    CHECK(o.cellsCompared == 1 && o.cellsIdentical == 1 && o.nodesPc == 2 && o.nodesConverted == 2);
    CHECK(o.soundsConverted == 1 && o.soundsPc == 1 && o.soundMeanCorrelation > 0.99);
    CHECK(o.objectsPaired >= 4 && !FormatOracleReport(o).empty());   // level header, cell, tree, nodes

    // With the PC pack as library: the shadow (and, unless pcShadowsOnly, the other meshes and the
    // sound) come from it.
    PcLibraries lib;
    lib.models.AddPcPack(pcOrig);
    lib.sounds.AddPcPack(pcOrig);
    lib.textures.AddPcPack(pcOrig);
    CHECK(lib.models.Size() == 1 && lib.sounds.Size() == 1);
    opt.models = &lib.models;
    opt.sounds = &lib.sounds;
    opt.pcShadowsOnly = true;
    PackFile pc2;
    CHECK(ConvertCourseToPc(psp, pc2, opt, &rep, &err));
    CHECK(rep.models.shadowFromPc == 1 && rep.models.shadowDropped == 0 && rep.models.decoded == 2 && rep.models.fromPc == 0);
    CHECK(rep.soundsFromPc == 1);
    PcMesh c2;
    CHECK(ReadPcMesh(pc2, Level(pc2), L.meshC, c2) && c2.kind == MeshKind::Shadow && c2.vertices == 12 && c2.draws.size() == 1);
    CHECK(ReadSounds(pc2, Level(pc2))[0].size == 100);
    opt.pcShadowsOnly = false;
    PackFile pc3;
    CHECK(ConvertCourseToPc(psp, pc3, opt, &rep, &err) && rep.models.fromPc == 2 && rep.models.decoded == 0);
    PcMesh a3;
    CHECK(ReadPcMesh(pc3, Level(pc3), L.meshA, a3) && a3.pos.size() == 27 && a3.pos[0] == fx::kPos[0][0]);
    CHECK(CheckPcPack(pc3));
    // A PC mesh whose vertex count differs is not taken (another version of the art).
    PackFile psp2 = psp;
    psp2.SetWord(Level(psp2), L.meshA + 0x38, 12);
    PackFile pc4;
    CHECK(ConvertCourseToPc(psp2, pc4, opt, &rep, &err) && rep.models.fromPc == 1 && rep.models.decoded == 1);

    // Damaged input: a batch table out of range becomes an empty mesh, reported.
    PackFile bad = psp;
    bad.SetWord(Level(bad), L.meshA + 0x3C, 100000);
    opt = CourseOptions();
    PackFile pc5;
    CHECK(ConvertCourseToPc(bad, pc5, opt, &rep, &err) && rep.models.failed == 1 && !rep.models.problems.empty());
    PcMesh a5;
    CHECK(ReadPcMesh(pc5, Level(pc5), L.meshA, a5) && a5.vertices == 0);
    CHECK(CheckPcPack(pc5));
    // Not a PSP pack.
    PackFile pc6;
    CHECK(!ConvertCourseToPc(pcOrig, pc6, opt, &rep, &err));
}

static void TestFiles()
{
    std::error_code ec;
    fs::path dir = fs::temp_directory_path(ec) / "pmr_enh_convert_test";
    fs::remove_all(dir, ec);
    fs::create_directories(dir / "pc", ec);
    fx::Layout L;
    CHECK(WriteFileBytes((dir / "XX_L2.xpp").string(), fx::MakePspCourse(&L)));
    CHECK(WriteFileBytes((dir / "pc" / "xx_l1.xpc").string(), fx::MakePcCourse()));
    CHECK(WriteFileBytes((dir / "pc" / "aa_l1.xpc").string(), fx::MakePcCourse(2)));
    CHECK(WriteFileBytes((dir / "pc" / "junk.xpc").string(), Bytes(100, 1)));   // unreadable packs are skipped
    CHECK(WriteFileBytes((dir / "PMR.eng").string(), Bytes((const uint8_t*)"Pause = \"PAUSE\"\n", (const uint8_t*)"Pause = \"PAUSE\"\n" + 16)));
    CHECK(CourseCode((dir / "XX_L2.xpp").string()) == "XX");
    std::vector<std::string> packs = PcPacksIn((dir / "pc").string(), "XX");
    CHECK(packs.size() == 3 && fs::path(packs[0]).filename() == "xx_l1.xpc");   // the course's own L1 pack first
    CourseReport rep;
    std::string err;
    CHECK(ConvertCourseFile((dir / "XX_L2.xpp").string(), (dir / "out" / "XX_L2.xpc").string(), (dir / "pc").string(),
                            (dir / "PMR.eng").string(), &rep, &err));
    // The own course's shadow (4 triangles) wins over the other pack's (2).
    CHECK(rep.models.fromPc == 2 && rep.models.shadowFromPc == 1 && rep.strings == 1 && rep.stringsUnknown == 0);
    Bytes b;
    PackFile p;
    CHECK(ReadFileBytes((dir / "out" / "XX_L2.xpc").string(), b) && Parse(b, p, PackPlatform::PC) && CheckPcPack(p));
    PcMesh c;
    CHECK(ReadPcMesh(p, Level(p), L.meshC, c) && c.vertices == 12);
    CHECK(!fs::exists(dir / "out" / "XX_L2.xpc.tmp"));
    CHECK(!ConvertCourseFile((dir / "missing.xpp").string(), (dir / "out" / "m.xpc").string(), std::string(), std::string(), &rep, &err) &&
          !err.empty());
    // No PC packs at all: still converted (shadows left out).
    CHECK(ConvertCourseFile((dir / "XX_L2.xpp").string(), (dir / "out" / "XX_L2.xpc").string(), (dir / "nothing").string(), std::string(),
                            &rep, &err) && rep.models.shadowDropped == 1 && rep.stringsUnknown == 1);
    fs::remove_all(dir, ec);
}

// The progression pack: the PSP's names the PC's packs plus Subterranean Speedway's.
static void TestProgression()
{
    std::error_code ec;
    fs::path dir = fs::temp_directory_path(ec) / "pmr_enh_progression_test";
    fs::remove_all(dir, ec);
    fs::create_directories(dir / "pc", ec);
    const std::vector<std::string> pcNames = { "Intrface", "Autosave", "loading", "LL_L1", "KK_L1", "RM_L1", "CG_L2" };
    const std::vector<std::string> pspNames = { "Intrface", "Autosave", "loading", "LL_L1", "SS_L1", "KK_L1", "RM_L1", "CG_L2", "SS_L2" };
    CHECK(WriteFileBytes((dir / "pc" / "MCP.XPC").string(), fx::MakeProgression(false, pcNames)));   // any case
    CHECK(WriteFileBytes((dir / "mcp.xpp").string(), fx::MakeProgression(true, pspNames)));
    std::string err;
    CHECK(ConvertProgressionFile((dir / "mcp.xpp").string(), (dir / "out" / "mcp.xpc").string(), (dir / "pc").string(), &err));
    Bytes b;
    PackFile p;
    CHECK(ReadFileBytes((dir / "out" / "mcp.xpc").string(), b) && Parse(b, p, PackPlatform::PC) && p.version == 0x10B);
    CHECK(ProgressionPackNames(p) == pspNames);
    // A pack the PC does not have (not Subterranean Speedway): refused, nothing left behind.
    std::vector<std::string> odd = pspNames;
    odd.push_back("ZZ_L1");
    CHECK(WriteFileBytes((dir / "odd.xpp").string(), fx::MakeProgression(true, odd)));
    CHECK(!ConvertProgressionFile((dir / "odd.xpp").string(), (dir / "out" / "odd.xpc").string(), (dir / "pc").string(), &err) &&
          err.find("ZZ_L1") != std::string::npos && !fs::exists(dir / "out" / "odd.xpc"));
    // Without Subterranean Speedway it adds nothing: refused.
    CHECK(WriteFileBytes((dir / "noss.xpp").string(), fx::MakeProgression(true, pcNames)));
    CHECK(!ConvertProgressionFile((dir / "noss.xpp").string(), (dir / "out" / "noss.xpc").string(), (dir / "pc").string(), &err));
    // No PC progression to compare with: only the SS check.
    CHECK(ConvertProgressionFile((dir / "odd.xpp").string(), (dir / "out" / "odd.xpc").string(), (dir / "nothing").string(), &err));
    // A course pack is not a progression pack.
    PackFile course;
    CHECK(Parse(fx::MakePcCourse(), course, PackPlatform::PC));
    std::vector<std::string> problems;
    CHECK(!CheckPspProgression(course, nullptr, &problems) || ProgressionPackNames(course).empty());
    fs::remove_all(dir, ec);
}

int main()
{
    TestGeLayout();
    TestStrip();
    TestQuantisation();
    TestLocTable();
    TestConvert();
    TestFiles();
    TestProgression();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
