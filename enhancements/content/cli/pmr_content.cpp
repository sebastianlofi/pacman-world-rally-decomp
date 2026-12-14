// pmr_content: command-line front end of the content importer core. Reads only the player's own
// files; writes only where it is told to (never into a game install).
//
//   pmr_content disc-ls <image>                          disc kind, id, container, file list
//   pmr_content disc-extract <image> <outdir> <name>...  copy files out (one pass, disc order)
//   pmr_content pack-info <pack> [--tex] [--snd]         directory, header words, tables
//   pmr_content pack-roundtrip <pack> [<out>] [--fresh]  parse + write; reports identical bytes
//                                                        (--fresh: pads recomputed, written as zeros)
//   pmr_content tex-dump <pack> <outdir> [<substr>...]   textures as PNG
//   pmr_content tex-convert <psp.xpp> <out.xpc>          PSP textures -> PC RGBA (texture stage only)
//   pmr_content tex-compare <pc.xpc> <psp.xpp|converted.xpc>  textures by name: size, format, difference
//   pmr_content snd-compare <pc.xpc> <psp.xpp>           sound descriptors and sample correlation
//   pmr_content course-convert <psp.xpp> <out.xpc> [--pc <dir>] [--loc <PMR.eng>]
//                                                        the whole PSP -> PC course conversion
//   pmr_content course-oracle <psp.xpp> <pc.xpc> [--pc <dir>] [--loc <PMR.eng>] [--keep <out.xpc>]
//                             [--pc-models]              converts with the geometry decoded from the
//                                                        PSP (PC packs only for textures and shadows;
//                                                        --pc-models: PC meshes by name too) and
//                                                        compares with the PC pack
//   pmr_content pack-check <pack.xpc>                    structure check of a PC pack
#include "content/Convert.h"
#include "content/DiscImage.h"
#include "content/Pack.h"
#include "content/Sound.h"
#include "content/Texture.h"
#include "content/convert/Course.h"
#include "content/convert/Oracle.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace pmr::enh::content;

static int Usage()
{
    std::fprintf(stderr,
        "usage:\n"
        "  pmr_content disc-ls <image>\n"
        "  pmr_content disc-extract <image> <outdir> <name>...\n"
        "  pmr_content pack-info <pack> [--tex] [--snd]\n"
        "  pmr_content pack-roundtrip <pack> [<out>] [--fresh]\n"
        "  pmr_content tex-dump <pack> <outdir> [<substr>...]\n"
        "  pmr_content tex-convert <psp.xpp> <out.xpc>\n"
        "  pmr_content tex-compare <pc.xpc> <other pack>\n"
        "  pmr_content snd-compare <pc.xpc> <psp.xpp>\n"
        "  pmr_content course-convert <psp.xpp> <out.xpc> [--pc <dir>] [--loc <PMR.eng>]\n"
        "  pmr_content course-oracle <psp.xpp> <pc.xpc> [--pc <dir>] [--loc <PMR.eng>] [--keep <out.xpc>] [--pc-models]\n"
        "  pmr_content pack-check <pack.xpc>\n");
    return 2;
}

static std::string BaseName(const std::string& p)
{
    size_t s = p.find_last_of("/\\");
    return s == std::string::npos ? p : p.substr(s + 1);
}

static bool LoadPack(const std::string& path, PackFile& pack, Bytes* rawOut = nullptr)
{
    Bytes raw;
    if (!ReadFileBytes(path, raw)) {
        std::fprintf(stderr, "cannot read %s\n", path.c_str());
        return false;
    }
    std::string err;
    if (!pack.Parse(raw, DetectPackPlatform(path, raw), &err)) {
        std::fprintf(stderr, "%s: %s\n", path.c_str(), err.c_str());
        return false;
    }
    if (rawOut)
        rawOut->swap(raw);
    return true;
}

static int DiscLs(const std::string& path)
{
    std::string err;
    std::unique_ptr<Disc> d = OpenDisc(path, &err);
    if (!d) {
        std::fprintf(stderr, "%s: %s\n", path.c_str(), err.c_str());
        return 1;
    }
    std::printf("%s disc, id %s, container %s, %zu files\n", DiscKindName(d->kind), d->gameId.c_str(), d->container.c_str(), d->files.size());
    for (const auto& f : d->files)
        std::printf("%12llu %10llu %s\n", (unsigned long long)f.offset, (unsigned long long)f.size, f.path.c_str());
    return 0;
}

static int DiscExtract(const std::string& path, const std::string& outDir, const std::vector<std::string>& names)
{
    std::string err;
    std::unique_ptr<Disc> d = OpenDisc(path, &err);
    if (!d) {
        std::fprintf(stderr, "%s: %s\n", path.c_str(), err.c_str());
        return 1;
    }
    std::vector<const DiscFile*> want;
    for (const auto& n : names) {
        const DiscFile* f = d->Find(n);
        if (!f) {
            std::fprintf(stderr, "not on the disc: %s\n", n.c_str());
            return 1;
        }
        want.push_back(f);
    }
    bool ok = d->ExtractInOrder(want, [&](const DiscFile& f, const Bytes& data) {
        std::string dst = outDir + "/" + BaseName(f.path);
        if (!WriteFileBytes(dst, data)) {
            std::fprintf(stderr, "cannot write %s\n", dst.c_str());
            return false;
        }
        std::printf("wrote %s (%zu bytes)\n", dst.c_str(), data.size());
        return true;
    });
    return ok ? 0 : 1;
}

static int PackInfo(const std::string& path, bool tex, bool snd)
{
    PackFile pack;
    if (!LoadPack(path, pack))
        return 1;
    std::printf("%s: %s pack, version 0x%X, %s-endian, %zu entries, trailer %zu bytes\n", BaseName(path).c_str(),
        PackPlatformName(pack.platform), pack.version, pack.bigEndian ? "big" : "little", pack.entries.size(), pack.trailer.size());
    for (const auto& e : pack.entries) {
        std::printf(" entry type 0x%X group %u id %u unk %u size 0x%X%s\n", e.type, e.group, e.id, e.unk, e.dirSize, e.opaque ? " (opaque)" : "");
        std::printf("  H:");
        for (size_t i = 0; i < e.header.size(); i++)
            std::printf(" %X", e.header[i]);
        std::printf("\n");
        if (e.opaque)
            continue;
        std::printf("  data 0x%zX, sound 0x%zX (%zu relocs), texfix %zu, links %zu, handlefix %zu, ptrfix %zu, relocs %zu, tail %zu\n",
            e.data.size(), e.soundData.size(), e.soundRelocs.size(), e.texFixups.size(), e.links.size(), e.handleFixups.size(),
            e.ptrFixups.size(), e.relocs.size(), e.tail.size());
        if (tex) {
            auto t = pack.Textures(e);
            for (size_t i = 0; i < t.size(); i++)
                std::printf("  tex %3zu fmt %02X mips %u %4ux%-4u a %08X b %08X %s\n", i, t[i].format, t[i].mips, t[i].Width(), t[i].Height(), t[i].a, t[i].b, t[i].name.c_str());
        }
        if (snd) {
            auto s = ReadSounds(pack, e);
            for (size_t i = 0; i < s.size(); i++)
                std::printf("  snd %3zu data %08X size %08X loop %08X rate %u w10 %X vol %04X flags %04X\n", i, s[i].data, s[i].size, s[i].loop, s[i].rate, s[i].w10, s[i].volume, s[i].flags);
        }
    }
    return 0;
}

static int PackRoundTrip(const std::string& path, const std::string& out, bool fresh)
{
    PackFile pack;
    Bytes raw;
    if (!LoadPack(path, pack, &raw))
        return 1;
    if (fresh) {
        // Drop every stored pad so the writer recomputes the layout (pads are written as zeros).
        for (auto& e : pack.entries) {
            e.soundPad.clear();
            e.tablePad.clear();
        }
    }
    Bytes written;
    std::string err;
    if (!pack.Write(written, &err)) {
        std::fprintf(stderr, "write failed: %s\n", err.c_str());
        return 1;
    }
    if (!out.empty() && !WriteFileBytes(out, written)) {
        std::fprintf(stderr, "cannot write %s\n", out.c_str());
        return 1;
    }
    bool same = written == raw;
    std::printf("%s: %zu bytes read, %zu written, %s (crc %08X / %08X)\n", BaseName(path).c_str(), raw.size(), written.size(),
        same ? "IDENTICAL" : "DIFFERENT", Crc32(raw.data(), raw.size()), Crc32(written.data(), written.size()));
    if (!same) {
        size_t i = 0;
        while (i < raw.size() && i < written.size() && raw[i] == written[i])
            i++;
        std::printf("first difference at 0x%zX\n", i);
    }
    return same ? 0 : 1;
}

static int TexDump(const std::string& path, const std::string& outDir, const std::vector<std::string>& filters)
{
    PackFile pack;
    if (!LoadPack(path, pack))
        return 1;
    int n = 0, bad = 0;
    for (const auto& e : pack.entries) {
        for (const auto& t : pack.Textures(e)) {
            bool want = filters.empty();
            for (const auto& f : filters)
                if (t.name.find(f) != std::string::npos)
                    want = true;
            if (!want)
                continue;
            Image img;
            std::string err;
            if (!DecodeTexture(pack, e, t, img, &err)) {
                std::printf("skip %s: %s (format %02X)\n", t.name.c_str(), err.c_str(), t.format);
                bad++;
                continue;
            }
            std::string stem = t.name.substr(0, t.name.rfind('.'));
            WriteFileBytes(outDir + "/" + stem + ".png", EncodePng(img));
            n++;
        }
    }
    std::printf("%d textures written, %d skipped\n", n, bad);
    return 0;
}

static int TexConvert(const std::string& in, const std::string& out)
{
    PackFile pack;
    if (!LoadPack(in, pack))
        return 1;
    ConvertReport rep;
    PackFile pc;
    std::string err;
    if (!ConvertPackTexturesToPc(pack, pc, &rep, &err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
    }
    Bytes data;
    if (!pc.Write(data, &err) || !WriteFileBytes(out, data)) {
        std::fprintf(stderr, "cannot write %s\n", out.c_str());
        return 1;
    }
    std::printf("%s -> %s: %u textures converted to PC 0xA0, %u failed, %u relocations moved\n", BaseName(in).c_str(), BaseName(out).c_str(),
        rep.converted, rep.failed, rep.relocsMoved);
    return rep.failed ? 1 : 0;
}

static int TexCompare(const std::string& pcPath, const std::string& otherPath)
{
    PackFile pc, other;
    if (!LoadPack(pcPath, pc) || !LoadPack(otherPath, other))
        return 1;
    struct Tex { const PackFile* pack; const PackFile::Entry* e; TexDesc d; };
    auto index = [](const PackFile& p) {
        std::map<std::string, Tex> m;
        for (const auto& e : p.entries)
            for (const auto& t : p.Textures(e))
                m.emplace(t.name, Tex{ &p, &e, t });
        return m;
    };
    auto a = index(pc), b = index(other);
    int both = 0, onlyB = 0, pcLarger = 0, equal = 0, decoded = 0, close = 0, failed = 0;
    double sum = 0, worst = 0;
    std::string worstName;
    for (const auto& kv : b) {
        auto it = a.find(kv.first);
        if (it == a.end()) {
            onlyB++;
            continue;
        }
        both++;
        const Tex& ta = it->second;
        const Tex& tb = kv.second;
        uint32_t areaA = ta.d.Width() * ta.d.Height(), areaB = tb.d.Width() * tb.d.Height();
        if (areaA > areaB) pcLarger++;
        if (areaA == areaB) equal++;
        Image ia, ib;
        if (!DecodeTexture(*ta.pack, *ta.e, ta.d, ia) || !DecodeTexture(*tb.pack, *tb.e, tb.d, ib)) {
            failed++;
            continue;
        }
        uint32_t w = std::min(ia.w, ib.w), h = std::min(ia.h, ib.h);
        Image da = Downscale(ia, w, h), db = Downscale(ib, w, h);
        double diff = MeanAbsDiff(da, db);
        decoded++;
        sum += diff;
        if (diff < 16) close++;
        if (diff > worst) {
            worst = diff;
            worstName = kv.first;
        }
    }
    std::printf("%s vs %s: %zu / %zu textures, %d by name in both, %d only in the second\n", BaseName(pcPath).c_str(), BaseName(otherPath).c_str(),
        a.size(), b.size(), both, onlyB);
    std::printf("  PC larger %d, equal size %d; decoded and compared %d (failed %d)\n", pcLarger, equal, decoded, failed);
    if (decoded)
        std::printf("  mean abs difference at the smaller size: avg %.2f, worst %.2f (%s); %d of %d below 16\n", sum / decoded, worst, worstName.c_str(), close, decoded);
    return 0;
}

static int SndCompare(const std::string& pcPath, const std::string& pspPath)
{
    PackFile pc, psp;
    if (!LoadPack(pcPath, pc) || !LoadPack(pspPath, psp))
        return 1;
    const PackFile::Entry* ea = nullptr;
    const PackFile::Entry* eb = nullptr;
    for (const auto& e : pc.entries)
        if (!e.soundData.empty()) ea = &e;
    for (const auto& e : psp.entries)
        if (!e.soundData.empty()) eb = &e;
    if (!ea || !eb) {
        std::printf("no sound block in one of the packs\n");
        return 1;
    }
    auto sa = ReadSounds(pc, *ea), sb = ReadSounds(psp, *eb);
    std::printf("sounds: PC %zu, other %zu\n", sa.size(), sb.size());
    size_t n = std::min(sa.size(), sb.size());
    double total = 0;
    int good = 0;
    for (size_t i = 0; i < n; i++) {
        if (sa[i].data + (uint64_t)sa[i].size > ea->soundData.size() || sb[i].data + (uint64_t)sb[i].size > eb->soundData.size())
            continue;
        auto pa = ReadPcm16(ea->soundData.data() + sa[i].data, sa[i].size, pc.bigEndian);
        auto pb = psp.platform == PackPlatform::PSP ? DecodePsAdpcm(eb->soundData.data() + sb[i].data, sb[i].size)
                                                    : ReadPcm16(eb->soundData.data() + sb[i].data, sb[i].size, psp.bigEndian);
        double c = Correlation(pa, pb, 40);   // the PSP data starts with one silent 28-sample frame
        total += c;
        if (c > 0.9) good++;
        if (i < 8 || c < 0.9)
            std::printf("  %3zu  PC %6u bytes (%u samples)  other %6u bytes (%zu samples)  rate %u/%u  corr %.3f\n", i, sa[i].size, sa[i].size / 2, sb[i].size, pb.size(), sa[i].rate, sb[i].rate, c);
    }
    std::printf("  mean correlation %.3f, %d of %zu above 0.9\n", n ? total / n : 0.0, good, n);
    return 0;
}

static std::string Option(std::vector<std::string>& args, const char* name)
{
    auto it = std::find(args.begin(), args.end(), name);
    if (it == args.end() || it + 1 == args.end())
        return std::string();
    std::string v = *(it + 1);
    args.erase(it, it + 2);
    return v;
}

static void PrintCourseReport(const CourseReport& r)
{
    std::printf("textures: %u from PC packs, %u decoded, %u failed\n", r.textures.fromPc, r.textures.converted, r.textures.failed);
    std::printf("models: %u, meshes %u: %u decoded, %u from PC packs, %u empty, %u skinned, shadows %u from PC / %u dropped, %u failed\n",
                r.models.models, r.models.meshes, r.models.decoded, r.models.fromPc, r.models.empty, r.models.skinned,
                r.models.shadowFromPc, r.models.shadowDropped, r.models.failed);
    std::printf("vertices: PSP source count %llu, written %llu\n", (unsigned long long)r.models.pspVertices,
                (unsigned long long)r.models.pcVertices);
    std::printf("sounds: %u (%u from PC packs, %u decoded); strings: %u (%u not in the text table)\n", r.sounds, r.soundsFromPc,
                r.soundsDecoded, r.strings, r.stringsUnknown);
    for (size_t i = 0; i < r.models.problems.size() && i < 20; i++)
        std::printf("  %s\n", r.models.problems[i].c_str());
    for (const std::string& p : r.problems)
        std::printf("  %s\n", p.c_str());
}

static int PackCheck(const std::string& path)
{
    PackFile p;
    if (!LoadPack(path, p))
        return 1;
    std::vector<std::string> problems;
    bool ok = CheckPcPack(p, &problems);
    for (const std::string& s : problems)
        std::printf("%s\n", s.c_str());
    std::printf("%s: %s\n", BaseName(path).c_str(), ok ? "ok" : "problems");
    return ok ? 0 : 1;
}

static int CourseConvert(std::vector<std::string> args)
{
    std::string pcDir = Option(args, "--pc"), loc = Option(args, "--loc");
    if (args.size() < 2)
        return Usage();
    auto t0 = std::chrono::steady_clock::now();
    CourseReport rep;
    std::string err;
    if (!ConvertCourseFile(args[0], args[1], pcDir, loc, &rep, &err)) {
        std::fprintf(stderr, "%s: %s\n", args[0].c_str(), err.c_str());
        return 1;
    }
    PrintCourseReport(rep);
    std::printf("written %s (%.1f s)\n", args[1].c_str(),
                std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return 0;
}

static int CourseOracle(std::vector<std::string> args)
{
    std::string pcDir = Option(args, "--pc"), locPath = Option(args, "--loc"), keep = Option(args, "--keep");
    bool pcModels = std::find(args.begin(), args.end(), "--pc-models") != args.end();
    args.erase(std::remove(args.begin(), args.end(), "--pc-models"), args.end());
    if (args.size() < 2)
        return Usage();
    PackFile psp, pcPack;
    if (!LoadPack(args[0], psp) || !LoadPack(args[1], pcPack))
        return 1;
    PcLibraries lib;
    std::string err;
    if (!pcDir.empty() && !BuildPcLibraries(PcPacksIn(pcDir, CourseCode(args[0])), psp, lib, &err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
    }
    LocTable loc;
    CourseOptions opt;
    opt.textures = &lib.textures;
    opt.models = &lib.models;
    opt.pcShadowsOnly = !pcModels;
    opt.sounds = nullptr;   // decoded ADPCM is what the oracle checks
    opt.loc = !locPath.empty() && loc.Load(locPath) ? &loc : nullptr;
    PackFile conv;
    CourseReport rep;
    if (!ConvertCourseToPc(psp, conv, opt, &rep, &err)) {
        std::fprintf(stderr, "convert: %s\n", err.c_str());
        return 1;
    }
    PrintCourseReport(rep);
    // Round trip through the writer, so the oracle sees what a written pack holds.
    Bytes out;
    PackFile back;
    if (!conv.Write(out, &err) || !back.Parse(out, PackPlatform::PC, &err)) {
        std::fprintf(stderr, "write / reparse: %s\n", err.c_str());
        return 1;
    }
    if (!keep.empty())
        WriteFileBytes(keep, out);
    std::vector<std::string> problems;
    if (!CheckPcPack(back, &problems))
        for (const std::string& p : problems)
            std::printf("check: %s\n", p.c_str());
    else
        std::printf("check: the converted pack passes the PC structure check\n");
    OracleReport o;
    if (!CompareCourses(back, pcPack, o, &err)) {
        std::fprintf(stderr, "oracle: %s\n", err.c_str());
        return 1;
    }
    std::printf("%s", FormatOracleReport(o).c_str());
    for (const std::string& n : o.notes)
        std::printf("  %s\n", n.c_str());
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 3)
        return Usage();
    std::string cmd = argv[1];
    std::vector<std::string> args(argv + 2, argv + argc);
    if (cmd == "disc-ls")
        return DiscLs(args[0]);
    if (cmd == "disc-extract" && args.size() >= 3)
        return DiscExtract(args[0], args[1], std::vector<std::string>(args.begin() + 2, args.end()));
    if (cmd == "pack-info") {
        bool tex = std::find(args.begin(), args.end(), "--tex") != args.end();
        bool snd = std::find(args.begin(), args.end(), "--snd") != args.end();
        return PackInfo(args[0], tex, snd);
    }
    if (cmd == "pack-roundtrip") {
        bool fresh = std::find(args.begin(), args.end(), "--fresh") != args.end();
        args.erase(std::remove(args.begin(), args.end(), "--fresh"), args.end());
        return PackRoundTrip(args[0], args.size() > 1 ? args[1] : std::string(), fresh);
    }
    if (cmd == "tex-dump" && args.size() >= 2)
        return TexDump(args[0], args[1], std::vector<std::string>(args.begin() + 2, args.end()));
    if (cmd == "tex-convert" && args.size() >= 2)
        return TexConvert(args[0], args[1]);
    if (cmd == "tex-compare" && args.size() >= 2)
        return TexCompare(args[0], args[1]);
    if (cmd == "snd-compare" && args.size() >= 2)
        return SndCompare(args[0], args[1]);
    if (cmd == "course-convert")
        return CourseConvert(args);
    if (cmd == "course-oracle")
        return CourseOracle(args);
    if (cmd == "pack-check")
        return PackCheck(args[0]);
    return Usage();
}
