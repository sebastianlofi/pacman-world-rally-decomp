// Tests for the content importer core (enhancements/content/). Synthetic data only: the disc
// images, archives and packs are built here (or come from content_vectors.inc, generated from
// random words / bytes); nothing from any game version.
#include "content/Bytes.h"
#include "content/Convert.h"
#include "content/DiscImage.h"
#include "content/Inflate.h"
#include "content/Lzma.h"
#include "content/Pack.h"
#include "content/SevenZip.h"
#include "content/Sound.h"
#include "content/Texture.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "content_vectors.inc"

using namespace pmr::enh::content;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static Bytes B(const unsigned char* p, size_t n) { return Bytes(p, p + n); }
static Bytes Text() { return B(kText, sizeof(kText)); }
static Bytes Data() { return B(kData, sizeof(kData)); }

static Bytes ReadAllSeq(SeqReader& r)
{
    Bytes out;
    uint8_t tmp[777];   // odd size: exercises partial reads
    for (;;) {
        size_t n = r.Read(tmp, sizeof(tmp));
        if (!n)
            break;
        out.insert(out.end(), tmp, tmp + n);
    }
    return out;
}

// ---------------------------------------------------------------------------------------------

static void TestInflate()
{
    const Bytes text = Text();
    struct { const unsigned char* p; size_t n; } v[] = {
        { kDeflateStored, sizeof(kDeflateStored) }, { kDeflateFixed, sizeof(kDeflateFixed) }, { kDeflateDynamic, sizeof(kDeflateDynamic) } };
    for (auto& x : v) {
        Bytes out;
        size_t used = 0;
        CHECK(InflateRaw(x.p, x.n, out, 0, &used));
        CHECK(out == text);
        CHECK(used == x.n);
    }
    Bytes z;
    CHECK(InflateZlib(kZlib, sizeof(kZlib), z));
    CHECK(z == text);
    // Limits and corruption.
    Bytes small;
    CHECK(!InflateRaw(kDeflateDynamic, sizeof(kDeflateDynamic), small, 100));
    Bytes bad(kDeflateDynamic, kDeflateDynamic + 40), junk;
    CHECK(!InflateRaw(bad.data(), bad.size(), junk));
    uint8_t reserved[] = { 0x07, 0, 0 };   // block type 3
    CHECK(!InflateRaw(reserved, sizeof(reserved), junk));
}

static void TestLzma()
{
    Bytes out;
    CHECK(DecodeLzmaAlone(B(kLzmaAlone, sizeof(kLzmaAlone)), out));
    CHECK(out == Text());
    // LZMA2 raw stream, 64 KB dictionary (property byte 10).
    auto src = std::make_shared<MemorySource>(B(kLzma2Raw, sizeof(kLzma2Raw)));
    std::unique_ptr<InBuffer> in(new InBuffer(src, 0, src->Size()));
    Lzma2Reader r(std::move(in), 10, ~0ull);
    Bytes all = ReadAllSeq(r);
    Bytes expect = Text();
    Bytes d = Data();
    expect.insert(expect.end(), d.begin(), d.end());
    CHECK(!r.Failed());
    CHECK(all == expect);
    // A corrupted LZMA stream fails (or at least does not give the text back) instead of looping.
    Bytes broken = B(kLzmaAlone, sizeof(kLzmaAlone));
    for (size_t i = 20; i < broken.size(); i += 7)
        broken[i] ^= 0x5A;
    Bytes junk;
    CHECK(!DecodeLzmaAlone(broken, junk) || junk != Text());
}

static void TestSevenZip()
{
    struct { const unsigned char* p; size_t n; } v[] = { { k7zLzma1, sizeof(k7zLzma1) }, { k7zLzma2, sizeof(k7zLzma2) }, { k7zStore, sizeof(k7zStore) } };
    for (auto& x : v) {
        SevenZipArchive a;
        CHECK(a.Open(std::make_shared<MemorySource>(B(x.p, x.n))));
        int found = 0;
        for (size_t i = 0; i < a.Files().size(); i++) {
            const auto& f = a.Files()[i];
            if (!f.hasStream)
                continue;
            std::unique_ptr<SeqReader> r = a.OpenFile(i);
            CHECK(r != nullptr);
            if (!r)
                continue;
            Bytes got = ReadAllSeq(*r);
            CHECK(!r->Failed());
            CHECK(!f.hasCrc || Crc32(got.data(), got.size()) == f.crc);
            if (f.name == "text.txt") {
                CHECK(got == Text());
                found++;
            }
            if (f.name == "sub/inner.bin") {
                CHECK(got == Data());
                found++;
            }
        }
        CHECK(found == 2);
    }
    SevenZipArchive bad;
    CHECK(!bad.Open(std::make_shared<MemorySource>(Text())));
    Bytes cut = B(k7zLzma1, sizeof(k7zLzma1));
    cut.resize(cut.size() - 10);
    CHECK(!bad.Open(std::make_shared<MemorySource>(cut)));
}

// ---------------------------------------------------------------------------------------------
// Synthetic disc images.

struct IsoFile { std::string dir, name; Bytes data; };

static void IsoDirRecord(Bytes& out, uint32_t lba, uint32_t size, uint8_t flags, const std::string& name)
{
    size_t len = 33 + name.size();
    len += len & 1;
    size_t p = out.size();
    out.resize(p + len, 0);
    out[p] = (uint8_t)len;
    PutLe32(&out[p + 2], lba);
    PutBe32(&out[p + 6], lba);
    PutLe32(&out[p + 10], size);
    PutBe32(&out[p + 14], size);
    out[p + 25] = flags;
    out[p + 32] = (uint8_t)name.size();
    std::memcpy(&out[p + 33], name.data(), name.size());
}

// Root at sector 18, one sub-directory at 19 (named by the files that have a dir), files from 20.
static Bytes MakeIso(const std::vector<IsoFile>& files, const char* sysId)
{
    uint32_t next = 20;
    std::vector<uint32_t> lbas;
    for (const auto& f : files) {
        lbas.push_back(next);
        next += f.data.empty() ? 1 : (uint32_t)((f.data.size() + 2047) / 2048);
    }
    Bytes img((size_t)next * 2048, 0);
    uint8_t* pvd = &img[16 * 2048];
    pvd[0] = 1;
    std::memcpy(pvd + 1, "CD001", 5);
    pvd[6] = 1;
    std::memset(pvd + 8, ' ', 64);
    std::memcpy(pvd + 8, sysId, std::strlen(sysId));
    std::memcpy(pvd + 40, "TESTVOL", 7);
    Bytes rootRec;
    IsoDirRecord(rootRec, 18, 2048, 2, std::string(1, '\0'));
    std::memcpy(pvd + 156, rootRec.data(), 34);
    uint8_t* term = &img[17 * 2048];
    term[0] = 255;
    std::memcpy(term + 1, "CD001", 5);
    Bytes root, sub;
    IsoDirRecord(root, 18, 2048, 2, std::string(1, '\0'));
    IsoDirRecord(root, 18, 2048, 2, std::string(1, '\1'));
    IsoDirRecord(sub, 19, 2048, 2, std::string(1, '\0'));
    IsoDirRecord(sub, 18, 2048, 2, std::string(1, '\1'));
    std::string subName;
    for (size_t i = 0; i < files.size(); i++) {
        Bytes& d = files[i].dir.empty() ? root : sub;
        if (!files[i].dir.empty())
            subName = files[i].dir;
        IsoDirRecord(d, lbas[i], (uint32_t)files[i].data.size(), 0, files[i].name + ";1");
        if (!files[i].data.empty())
            std::memcpy(&img[(size_t)lbas[i] * 2048], files[i].data.data(), files[i].data.size());
    }
    if (!subName.empty())
        IsoDirRecord(root, 19, 2048, 2, subName);
    std::memcpy(&img[18 * 2048], root.data(), root.size());
    std::memcpy(&img[19 * 2048], sub.data(), sub.size());
    return img;
}

// CSO v1 with 2 KB blocks: odd blocks stored plain (index bit 31), even ones as stored-deflate.
static Bytes MakeCso(const Bytes& iso)
{
    const uint32_t bs = 2048;
    uint32_t blocks = (uint32_t)((iso.size() + bs - 1) / bs);
    Bytes out(0x18 + 4 * (blocks + 1), 0);
    std::memcpy(out.data(), "CISO", 4);
    PutLe32(&out[4], 0x18);
    PutLe32(&out[8], (uint32_t)iso.size());
    PutLe32(&out[0x10], bs);
    out[0x14] = 1;
    std::vector<uint32_t> index;
    for (uint32_t b = 0; b < blocks; b++) {
        index.push_back((uint32_t)out.size() | ((b & 1) ? 0x80000000u : 0));
        Bytes blk(iso.begin() + (long)b * bs, iso.begin() + (long)std::min<size_t>(iso.size(), (size_t)(b + 1) * bs));
        blk.resize(bs, 0);
        if (!(b & 1)) {
            uint8_t h[5] = { 1, (uint8_t)bs, (uint8_t)(bs >> 8), (uint8_t)~bs, (uint8_t)(~bs >> 8) };
            out.insert(out.end(), h, h + 5);
        }
        out.insert(out.end(), blk.begin(), blk.end());
    }
    index.push_back((uint32_t)out.size());
    for (size_t i = 0; i < index.size(); i++)
        PutLe32(&out[0x18 + 4 * i], index[i]);
    return out;
}

static void TestIsoAndCso()
{
    const char* umd = "ULES-99999|0000000000000001|0001|G";
    std::vector<IsoFile> files = {
        { "", "UMD_DATA.BIN", B((const unsigned char*)umd, std::strlen(umd)) },
        { "", "TEXT.TXT", Text() },
        { "", "EMPTY.BIN", Bytes() },
        { "USRDIR", "INNER.BIN", Data() },
    };
    Bytes iso = MakeIso(files, "PSP GAME");
    std::string err;
    std::unique_ptr<Disc> d = OpenDiscSource(std::make_shared<MemorySource>(iso), "x.iso", &err);
    CHECK(d != nullptr);
    if (!d)
        return;
    CHECK(d->kind == DiscKind::Psp);
    CHECK(d->gameId == "ULES-99999");
    CHECK(d->container == "iso");
    const DiscFile* t = d->Find("text.txt");
    const DiscFile* in = d->Find("usrdir/inner.bin");
    CHECK(t && in && d->Find("INNER.BIN") == in && d->Find("EMPTY.BIN") && !d->Find("missing"));
    Bytes got;
    CHECK(t && d->ReadFile(*t, got) && got == Text());
    CHECK(in && d->ReadFile(*in, got) && got == Data());
    // The same image as a CSO.
    Bytes cso = MakeCso(iso);
    std::unique_ptr<Disc> c = OpenDiscSource(std::make_shared<MemorySource>(cso), "x.cso", &err);
    CHECK(c != nullptr && c->container == "cso" && c->kind == DiscKind::Psp);
    if (c) {
        const DiscFile* ci = c->Find("INNER.BIN");
        CHECK(ci && c->ReadFile(*ci, got) && got == Data());
        // ExtractInOrder visits files by disc offset.
        std::vector<const DiscFile*> want = { c->Find("INNER.BIN"), c->Find("TEXT.TXT") };
        std::vector<std::string> order;
        CHECK(c->ExtractInOrder(want, [&](const DiscFile& f, const Bytes&) { order.push_back(f.path); return true; }));
        CHECK(order.size() == 2 && order[0] == "TEXT.TXT");
    }
    // PS2: SYSTEM.CNF names the boot file.
    const char* cnf = "BOOT2 = cdrom0:\\SLUS_999.99;1\r\nVER = 1.00\r\n";
    std::vector<IsoFile> ps2 = { { "", "SYSTEM.CNF", B((const unsigned char*)cnf, std::strlen(cnf)) } };
    std::unique_ptr<Disc> p = OpenDiscSource(std::make_shared<MemorySource>(MakeIso(ps2, "PLAYSTATION")), "y.iso", &err);
    CHECK(p && p->kind == DiscKind::Ps2 && p->gameId == "SLUS_999.99");
    // Not a disc.
    CHECK(!OpenDiscSource(std::make_shared<MemorySource>(Text()), "z.iso", &err));
}

static Bytes MakeGcDisc()
{
    // FST: root, "dir" (entries 1..2), "dir/a.bin", "b.txt".
    Bytes strings;
    auto name = [&](const char* s) { uint32_t o = (uint32_t)strings.size(); strings.insert(strings.end(), s, s + std::strlen(s) + 1); return o; };
    uint32_t nDir = name("dir"), nA = name("a.bin"), nB = name("b.txt");
    const uint32_t fstOff = 0x2000, dataA = 0x3000, dataB = 0x3800;
    Bytes fst(4 * 12, 0);
    auto ent = [&](int i, uint32_t w0, uint32_t w1, uint32_t w2) { PutBe32(&fst[i * 12], w0); PutBe32(&fst[i * 12 + 4], w1); PutBe32(&fst[i * 12 + 8], w2); };
    ent(0, 0x01000000, 0, 4);
    ent(1, 0x01000000 | nDir, 0, 3);
    ent(2, nA, dataA, (uint32_t)Data().size());
    ent(3, nB, dataB, (uint32_t)Text().size());
    fst.insert(fst.end(), strings.begin(), strings.end());
    Bytes img(0x5000, 0);   // b.txt (2303 bytes) ends at 0x40FF
    std::memcpy(img.data(), "GTEST1", 6);
    PutBe32(&img[0x1C], 0xC2339F3D);
    PutBe32(&img[0x424], fstOff);
    PutBe32(&img[0x428], (uint32_t)fst.size());
    std::memcpy(&img[fstOff], fst.data(), fst.size());
    Bytes d = Data(), t = Text();
    std::memcpy(&img[dataA], d.data(), d.size());
    std::memcpy(&img[dataB], t.data(), t.size());
    return img;
}

static void TestGameCube()
{
    Bytes img = MakeGcDisc();
    std::string err;
    std::unique_ptr<Disc> d = OpenDiscSource(std::make_shared<MemorySource>(img), "g.iso", &err);
    CHECK(d && d->kind == DiscKind::GameCube && d->gameId == "GTEST1");
    if (d) {
        Bytes got;
        const DiscFile* a = d->Find("dir/a.bin");
        CHECK(a && d->ReadFile(*a, got) && got == Data());
        const DiscFile* b = d->Find("b.txt");
        CHECK(b && d->ReadFile(*b, got) && got == Text());
    }
    // CISO: 0x8000-byte blocks; blocks 0 and 3 stored, 1 and 2 absent (read as zeros).
    const uint32_t bs = 0x8000;
    Bytes ciso(0x8000, 0);
    std::memcpy(ciso.data(), "CISO", 4);
    PutLe32(&ciso[4], bs);
    ciso[8] = 1;
    ciso[8 + 3] = 1;
    Bytes block0 = img;
    block0.resize(bs, 0);
    ciso.insert(ciso.end(), block0.begin(), block0.end());
    Bytes block3(bs, 0xAB);
    ciso.insert(ciso.end(), block3.begin(), block3.end());
    std::unique_ptr<Disc> c = OpenDiscSource(std::make_shared<MemorySource>(ciso), "g.ciso", &err);
    CHECK(c && c->container == "ciso" && c->kind == DiscKind::GameCube);
    if (c) {
        Bytes got;
        const DiscFile* b = c->Find("b.txt");
        CHECK(b && c->ReadFile(*b, got) && got == Text());
        CHECK(c->image->Size() == 4ull * bs);
        uint8_t z[4], ab[4];
        CHECK(c->image->Read(bs * 2 + 10, z, 4) && z[0] == 0 && z[3] == 0);
        CHECK(c->image->Read(bs * 3 + 10, ab, 4) && ab[0] == 0xAB);
    }
}

static void TestStreamSource()
{
    // A 7z member streamed: forward reads, head cache, restart on a backwards read.
    auto arc = std::make_shared<SevenZipArchive>();
    CHECK(arc->Open(std::make_shared<MemorySource>(B(k7zLzma1, sizeof(k7zLzma1)))));
    size_t idx = 0;
    for (size_t i = 0; i < arc->Files().size(); i++)
        if (arc->Files()[i].name == "text.txt")
            idx = i;
    StreamSource s([arc, idx]() { return arc->OpenFile(idx); }, arc->Files()[idx].size, 64);
    const Bytes text = Text();
    uint8_t buf[100];
    CHECK(s.Read(10, buf, 20) && std::memcmp(buf, &text[10], 20) == 0);    // fills the head
    CHECK(s.Read(1000, buf, 100) && std::memcmp(buf, &text[1000], 100) == 0);
    CHECK(s.Read(1500, buf, 50) && std::memcmp(buf, &text[1500], 50) == 0);
    unsigned before = s.Restarts();
    CHECK(s.Read(500, buf, 10) && std::memcmp(buf, &text[500], 10) == 0);   // backwards: restart
    CHECK(s.Restarts() == before + 1);
    CHECK(s.Read(0, buf, 30) && std::memcmp(buf, &text[0], 30) == 0);       // from the head cache
    CHECK(s.Restarts() == before + 1);
    CHECK(!s.Read(text.size() - 5, buf, 10));
}

// ---------------------------------------------------------------------------------------------
// Packs.

static PackFile::Entry MakeEntry(size_t headerWords, uint32_t group, uint32_t id, bool sound)
{
    PackFile::Entry e;
    e.type = headerWords == 0x20 ? 0x112 : 0x10B;
    e.group = group;
    e.id = id;
    e.header.assign(headerWords, 0);
    e.data.resize(0x400);
    for (size_t i = 0; i < e.data.size(); i++)
        e.data[i] = (uint8_t)(i * 7 + group);
    if (sound) {
        e.soundData.assign(0x64, 0x11);
        e.soundRelocs = { 0, 4, 8 };
        e.header[kH_SoundCount] = 3;
    }
    e.texFixups = { { 0x10, 0 }, { 0x14, 0x00030001 } };
    e.links = { { 0x40, 0 } };
    e.handleFixups = { { 0x18, 2 } };
    e.ptrFixups = { { 0x20, 0 }, { 0x24, 0x00080005 } };
    e.relocs = { 0x00, 0x04, 0x08 };
    return e;
}

static void TestPackRoundTrip()
{
    for (int variant = 0; variant < 3; variant++) {
        PackFile p;
        p.platform = variant == 0 ? PackPlatform::PC : variant == 1 ? PackPlatform::PSP : PackPlatform::GameCube;
        p.version = variant == 1 ? 0x112 : 0x10B;
        p.bigEndian = variant == 2;
        p.entries.push_back(MakeEntry(p.HeaderWords(), 3, 0, false));
        p.entries.push_back(MakeEntry(p.HeaderWords(), 4, 0, true));
        p.trailer.assign(0x80, ' ');
        Bytes file;
        CHECK(p.Write(file));
        PackFile q;
        std::string err;
        CHECK(q.Parse(file, PackPlatform::Unknown, &err));
        CHECK(q.platform == p.platform);
        CHECK(q.bigEndian == p.bigEndian && q.entries.size() == 2);
        if (q.entries.size() != 2)
            continue;
        const PackFile::Entry& e = q.entries[1];
        CHECK(e.group == 4 && e.id == 0 && e.data == p.entries[1].data && e.soundData == p.entries[1].soundData);
        CHECK(e.soundRelocs.size() == 3 && e.texFixups.size() == 2 && e.texFixups[1].ref == 0x00030001);
        CHECK(e.links.size() == 1 && e.handleFixups.size() == 1 && e.ptrFixups.size() == 2 && e.relocs.size() == 3);
        CHECK(e.H(kH_DataSize) == 0x400 && e.H(kH_SoundSize) == 0x64 && e.H(kH_Relocs) == 3 && e.H(kH_PtrFixups) == 2);
        CHECK(e.dirSize > 0x400 && q.trailer.size() == 0x80);
        Bytes again;
        CHECK(q.Write(again) && again == file);
        // The directory: the first entry right after it, the second right after the first.
        uint32_t off0 = Rd32(&file[16 + 20], p.bigEndian);
        uint32_t size0 = Rd32(&file[16 + 16], p.bigEndian);
        uint32_t off1 = Rd32(&file[16 + 24 + 20], p.bigEndian);
        CHECK(off0 == 0 && off1 == size0);
        // Changing the data recomputes the layout.
        q.entries[1].data.resize(0x433, 0x5A);
        Bytes grown;
        CHECK(q.Write(grown));
        PackFile r;
        CHECK(r.Parse(grown, PackPlatform::Unknown) && r.entries.size() == 2);
        if (r.entries.size() == 2)
            CHECK(r.entries[1].data.size() == 0x433 && r.entries[1].H(kH_DataSize) == 0x433);
    }
    // Pads with non-zero bytes are kept byte for byte.
    PackFile p;
    p.platform = PackPlatform::PC;
    p.entries.push_back(MakeEntry(0x1E, 4, 0, true));
    p.entries[0].soundPad.assign(0x14, 0xEE);   // 3 sound relocations = 12 bytes, padded to 32
    p.entries[0].tablePad.assign(0x18, 0xCD);   // 4 table records = 32 bytes: no pad ...
    p.entries[0].tablePad.clear();
    p.entries[0].texFixups.push_back({ 0x30, 1 });   // ... 5 records = 40 bytes: pad 24
    p.entries[0].tablePad.assign(0x18, 0xCD);
    p.trailer.assign(0x80, ' ');
    Bytes f1;
    CHECK(p.Write(f1));
    PackFile q;
    CHECK(q.Parse(f1, PackPlatform::PC));
    CHECK(q.entries.size() == 1 && q.entries[0].soundPad == p.entries[0].soundPad && q.entries[0].tablePad == p.entries[0].tablePad);
    Bytes f2;
    CHECK(q.Write(f2) && f2 == f1);
    PackFile::Entry* found = q.Find(4, 0);
    CHECK(found && !q.Find(4, 1));
    // Bad input.
    PackFile bad;
    CHECK(!bad.Parse(Text(), PackPlatform::Unknown));
    Bytes trunc(f1.begin(), f1.begin() + 0x60);
    CHECK(!bad.Parse(trunc, PackPlatform::PC));
    CHECK(DetectPackPlatform("x.XPP", Bytes()) == PackPlatform::PSP && DetectPackPlatform("x.xgc", Bytes()) == PackPlatform::GameCube);
}

// ---------------------------------------------------------------------------------------------
// Textures.

static void TestDxtAndCmpr()
{
    // DXT1: c0 red, c1 blue, indices 0,1,2,3 in the first row.
    uint8_t blk[8] = { 0x00, 0xF8, 0x1F, 0x00, 0xE4, 0, 0, 0 };
    uint8_t px[4 * 4 * 4];
    DecodeDxt1(blk, 4, 4, px);
    CHECK(px[0] == 255 && px[2] == 0 && px[3] == 255);           // red
    CHECK(px[4] == 0 && px[6] == 255);                            // blue
    CHECK(px[8] == 170 && px[10] == 85);                          // 2/3 red + 1/3 blue
    CHECK(px[12] == 85 && px[14] == 170);
    // DXT1 3-colour mode (c0 <= c1): index 3 is transparent.
    uint8_t blk3[8] = { 0x1F, 0x00, 0x00, 0xF8, 0xC0, 0, 0, 0 };
    DecodeDxt1(blk3, 4, 4, px);
    CHECK(px[3 * 4 + 3] == 0);
    // DXT5 alpha: a0 = 255, a1 = 0; texel 0 index 1 (= 0), texel 1 index 0 (= 255).
    uint8_t blk5[16] = { 255, 0, 0x01, 0, 0, 0, 0, 0, 0x00, 0xF8, 0x00, 0xF8, 0, 0, 0, 0 };
    DecodeDxt5(blk5, 4, 4, px);
    CHECK(px[3] == 0 && px[7] == 255);
    CHECK(DxtSize(8, 8, false) == 32 && DxtSize(8, 8, true) == 64 && DxtSize(2, 2, false) == 8);
    // GX CMPR: four sub-blocks; the top-right one is pure green.
    uint8_t cmpr[32] = {};
    for (int s = 0; s < 4; s++) {
        uint16_t c = s == 1 ? 0x07E0 : 0xF800;
        cmpr[s * 8] = (uint8_t)(c >> 8);
        cmpr[s * 8 + 1] = (uint8_t)c;
    }
    uint8_t g[8 * 8 * 4];
    DecodeGcCmpr(cmpr, 8, 8, g);
    CHECK(g[0] == 255 && g[1] == 0);                                     // (0,0) red
    CHECK(g[(0 * 8 + 5) * 4 + 1] == 255 && g[(0 * 8 + 5) * 4] == 0);     // (5,0) green
    CHECK(g[(6 * 8 + 6) * 4] == 255);                                    // (6,6) red
}

static void TestSwizzle()
{
    Bytes lin(64 * 16);
    for (size_t i = 0; i < lin.size(); i++)
        lin[i] = (uint8_t)(i * 13 + 1);
    Bytes sw(lin.size()), back(lin.size());
    PspSwizzle(lin.data(), 64, 16, sw.data());
    CHECK(sw != lin);
    // The first 16-byte piece is row 0, bytes 0..15; the second is row 1, bytes 0..15.
    CHECK(std::memcmp(sw.data(), lin.data(), 16) == 0 && std::memcmp(sw.data() + 16, lin.data() + 64, 16) == 0);
    PspUnswizzle(sw.data(), 64, 16, back.data());
    CHECK(back == lin);
    CHECK(PspPixelBytes(0xC8, 32, 8) == 256 && PspPixelBytes(0x44, 8, 8) == 16 * 8 && PspPixelBytes(0x48, 4, 2) == 16 * 8);
    CHECK(PspPixelBytes(0xA5, 8, 8) == 0);
    CHECK(PcTextureBytes(0xA0, 0, 16, 16) == 1024 && PcTextureBytes(0xA0, 2, 16, 16) == 1024 + 256 + 64);
    CHECK(PcTextureBytes(0x18, 0, 8, 8) == 192 && PcTextureBytes(0x41, 3, 16, 16) == 128 && PcTextureBytes(0xC5, 0, 16, 16) == 256);
}

// A PSP pack with two textures: T8 32x8 and T4 64x8, CLUTs RGBA8888, pixels swizzled.
static PackFile MakePspTexturePack(Image& expectT8, Image& expectT4)
{
    PackFile p;
    p.platform = PackPlatform::PSP;
    p.version = 0x112;
    PackFile::Entry e;
    e.type = 0x112;
    e.group = 4;
    e.header.assign(0x20, 0);
    const uint32_t table = 0x40, rec8 = 0xC0, rec4 = 0xD0, clut8 = 0x100, clut4 = 0x500, pix8 = 0x600, pix4 = 0x700;
    e.data.assign(0x800, 0);
    e.header[kH_TexTable] = table;
    e.header[kH_TexCount] = 2;
    auto desc = [&](int i, uint8_t fmt, uint8_t lw, uint8_t lh, uint32_t rec, const char* name) {
        uint8_t* d = &e.data[table + 0x40 * i];
        d[0] = fmt;
        d[2] = lw;
        d[3] = lh;
        PutLe32(d + 4, rec);
        std::memcpy(d + 12, name, std::strlen(name));
        e.relocs.push_back(table + 0x40 * i + 4);
    };
    desc(0, 0xC8, 5, 3, rec8, "t8.btf");
    desc(1, 0x44, 6, 3, rec4, "t4.btf");
    PutLe32(&e.data[rec8], clut8);
    PutLe32(&e.data[rec8 + 4], pix8);
    PutLe32(&e.data[rec4], clut4);
    PutLe32(&e.data[rec4 + 4], pix4);
    e.relocs.push_back(0x1234);   // an unrelated relocation stays
    for (int i = 0; i < 256; i++) {
        uint8_t* c = &e.data[clut8 + 4 * i];
        c[0] = (uint8_t)i;
        c[1] = (uint8_t)(255 - i);
        c[2] = (uint8_t)(i * 3);
        c[3] = (uint8_t)(i | 0x80);
    }
    for (int i = 0; i < 16; i++) {
        uint8_t* c = &e.data[clut4 + 4 * i];
        c[0] = (uint8_t)(i * 16);
        c[1] = 7;
        c[2] = (uint8_t)(255 - i * 16);
        c[3] = 255;
    }
    Bytes lin8(32 * 8), lin4(32 * 8);   // T4 64x8: 32 bytes a row
    for (size_t i = 0; i < lin8.size(); i++)
        lin8[i] = (uint8_t)((i * 37) & 0xFF);
    for (size_t i = 0; i < lin4.size(); i++)
        lin4[i] = (uint8_t)((i * 11) & 0xFF);
    PspSwizzle(lin8.data(), 32, 8, &e.data[pix8]);
    PspSwizzle(lin4.data(), 32, 8, &e.data[pix4]);
    expectT8.w = 32;
    expectT8.h = 8;
    expectT8.rgba.resize(32 * 8 * 4);
    for (int i = 0; i < 32 * 8; i++)
        std::memcpy(&expectT8.rgba[(size_t)i * 4], &e.data[clut8 + 4 * lin8[(size_t)i]], 4);
    expectT4.w = 64;
    expectT4.h = 8;
    expectT4.rgba.resize(64 * 8 * 4);
    for (int i = 0; i < 64 * 8; i++) {
        uint8_t b = lin4[(size_t)i / 2];
        int v = (i & 1) ? b >> 4 : b & 15;   // low nibble first
        std::memcpy(&expectT4.rgba[(size_t)i * 4], &e.data[clut4 + 4 * v], 4);
    }
    p.entries.push_back(e);
    p.trailer.assign(0x80, ' ');
    return p;
}

static void TestPspTexturesAndConvert()
{
    Image e8, e4;
    PackFile psp = MakePspTexturePack(e8, e4);
    Bytes file;
    CHECK(psp.Write(file));
    PackFile q;
    CHECK(q.Parse(file, PackPlatform::Unknown) && q.platform == PackPlatform::PSP);
    auto t = q.Textures(q.entries[0]);
    CHECK(t.size() == 2 && t[0].name == "t8.btf" && t[0].Width() == 32 && t[1].format == 0x44);
    if (t.size() != 2)
        return;
    Image img;
    std::string err;
    CHECK(DecodeTexture(q, q.entries[0], t[0], img, &err) && img.rgba == e8.rgba);
    CHECK(DecodeTexture(q, q.entries[0], t[1], img, &err) && img.rgba == e4.rgba);
    // Texture stage of the PSP -> PC conversion.
    PackFile pc;
    ConvertReport rep;
    CHECK(ConvertPackTexturesToPc(q, pc, &rep, &err));
    CHECK(rep.converted == 2 && rep.failed == 0 && rep.relocsMoved == 2);
    CHECK(pc.platform == PackPlatform::PC && pc.version == 0x10B && pc.entries[0].header.size() == 0x1E && pc.entries[0].type == 0x10B);
    Bytes pcFile;
    CHECK(pc.Write(pcFile));
    PackFile r;
    CHECK(r.Parse(pcFile, PackPlatform::PC));
    auto pt = r.Textures(r.entries[0]);
    CHECK(pt.size() == 2 && pt[0].format == 0xA0 && pt[0].a == 0 && pt[0].b % 32 == 0);
    CHECK(DecodeTexture(r, r.entries[0], pt[0], img) && img.rgba == e8.rgba);
    CHECK(DecodeTexture(r, r.entries[0], pt[1], img) && img.rgba == e4.rgba);
    bool has8 = false, has4 = false, old = false, other = false;
    for (uint32_t x : r.entries[0].relocs) {
        has8 |= x == 0x40 + 8;
        has4 |= x == 0x80 + 8;
        old |= x == 0x40 + 4 || x == 0x80 + 4;
        other |= x == 0x1234;
    }
    CHECK(has8 && has4 && !old && other);
    // With a PC library texture of the same name, its PC data is used.
    PackFile lib;
    lib.platform = PackPlatform::PC;
    PackFile::Entry le;
    le.group = 4;
    le.header.assign(0x1E, 0);
    le.data.assign(0x80 + 64 * 64 / 2, 0x33);   // one DXT1 64x64 texture at 0x80
    le.header[kH_TexTable] = 0;
    le.header[kH_TexCount] = 1;
    std::memset(&le.data[0], 0, 0x40);
    le.data[0] = 0x41;
    le.data[2] = 6;
    le.data[3] = 6;
    PutLe32(&le.data[8], 0x80);
    std::memcpy(&le.data[12], "t4.btf", 6);
    lib.entries.push_back(le);
    TextureLibrary tl;
    tl.AddPcPack(lib);
    CHECK(tl.Size() == 1 && tl.Find("t4.btf") && !tl.Find("t8.btf"));
    PackFile pc2;
    CHECK(ConvertPackTexturesToPc(q, pc2, &rep, nullptr, &tl) && rep.fromPc == 1 && rep.converted == 1);
    auto pt2 = pc2.Textures(pc2.entries[0]);
    CHECK(pt2.size() == 2 && pt2[1].format == 0x41 && pt2[1].Width() == 64);
    // Not a PSP pack.
    CHECK(!ConvertPackTexturesToPc(r, pc2, &rep, &err));
    // Comparison helpers.
    Image half = Downscale(e4, 32, 4);
    CHECK(half.w == 32 && half.h == 4 && half.rgba.size() == 32 * 4 * 4);
    CHECK(MeanAbsDiff(e8, e8) == 0.0 && MeanAbsDiff(e8, e4) == 255.0);
    // PNG: signature, IHDR, and the zlib payload decodes to the filtered rows.
    Bytes png = EncodePng(e8);
    CHECK(png.size() > 60 && png[1] == 'P' && Be32(&png[16]) == 32 && Be32(&png[20]) == 8);
    uint32_t idatLen = Be32(&png[33]);
    Bytes raw;
    CHECK(std::memcmp(&png[37], "IDAT", 4) == 0 && InflateZlib(&png[41], idatLen, raw) && raw.size() == (32 * 4 + 1) * 8);
    // PNG reader: our own files round-trip; a zlib-compressed RGB file with Sub / Up / Average /
    // Paeth rows (made with Python's zlib) decodes to its pixels; damage is refused.
    Image back;
    CHECK(DecodePng(png.data(), png.size(), &back) && back.w == e8.w && back.h == e8.h && back.rgba == e8.rgba);
    static const uint8_t kFiltered[] = {
        0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x04,
        0x00, 0x00, 0x00, 0x04, 0x08, 0x02, 0x00, 0x00, 0x00, 0x26, 0x93, 0x09, 0x29, 0x00, 0x00, 0x00, 0x24, 0x49, 0x44, 0x41,
        0x54, 0x78, 0xDA, 0x63, 0x64, 0x60, 0x38, 0xA1, 0xC1, 0xFB, 0x08, 0x82, 0x98, 0xD8, 0x6D, 0xBE, 0xC2, 0x11, 0x33, 0x77,
        0x54, 0x88, 0x84, 0xEA, 0x1B, 0x08, 0x62, 0x01, 0x89, 0xF1, 0x42, 0x11, 0x00, 0xB6, 0x65, 0x11, 0x7F, 0x11, 0xCC, 0xE9,
        0x50, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82 };
    Image f;
    CHECK(DecodePng(kFiltered, sizeof(kFiltered), &f) && f.w == 4 && f.h == 4);
    bool same = f.rgba.size() == 64;
    for (int y = 0; y < 4 && same; y++)
        for (int x = 0; x < 4; x++) {
            const uint8_t* q = &f.rgba[(size_t)(y * 4 + x) * 4];
            same &= q[0] == (x * 40 + y * 7) % 256 && q[1] == (x * 13 + y * 60) % 256 &&
                    q[2] == ((200 - x * 30 - y * 11) % 256 + 256) % 256 && q[3] == 255;
        }
    CHECK(same);
    Bytes bad(kFiltered, kFiltered + sizeof(kFiltered));
    bad[45] ^= 0x40;   // inside IDAT: the chunk CRC no longer matches
    CHECK(!DecodePng(bad.data(), bad.size(), &f));
    CHECK(!DecodePng(kFiltered, 40, &f) && !DecodePng(png.data(), 8, &f));
}

static void TestSound()
{
    // Predictor 0, shift 12: samples are the signed nibbles (low nibble first); end flag in frame 2.
    uint8_t vag[32] = {};
    vag[0] = 0x0C;
    for (int i = 0; i < 14; i++)
        vag[2 + i] = (uint8_t)((i & 7) | (((15 - i) & 15) << 4));
    vag[16] = 0x0C;
    vag[17] = 1;
    auto s = DecodePsAdpcm(vag, sizeof(vag));
    CHECK(s.size() == 56);
    CHECK(s[0] == 0 && s[1] == -1 && s[2] == 1 && s[3] == -2 && s[28] == 0);
    // Predictor 1 carries the previous sample (60 / 64).
    uint8_t vag2[16] = { 0x10 | 12, 0, 0x07 };
    auto s2 = DecodePsAdpcm(vag2, 16);
    CHECK(s2[0] == 7 && s2[1] == (7 * 60 + 32) >> 6);
    uint8_t pcm[4] = { 0x34, 0x12, 0xFF, 0xFF };
    auto le = ReadPcm16(pcm, 4, false);
    auto be = ReadPcm16(pcm, 4, true);
    CHECK(le[0] == 0x1234 && le[1] == -1 && be[0] == 0x3412);
    std::vector<int16_t> a(200), b(230, 0);
    for (int i = 0; i < 200; i++)
        a[(size_t)i] = (int16_t)((i * 37 % 101) * 100 - 5000);
    for (int i = 0; i < 200; i++)
        b[(size_t)i + 28] = a[(size_t)i];
    CHECK(Correlation(a, b, 40) > 0.99 && Correlation(a, b, 8) < 0.9);
    // Descriptors in a sound block.
    PackFile p;
    p.platform = PackPlatform::PC;
    PackFile::Entry e;
    e.header.assign(0x1E, 0);
    e.header[kH_SoundCount] = 2;
    e.soundData.assign(0x80, 0);
    SoundDesc d;
    d.data = 0x40;
    d.size = 0x20;
    d.loop = 0xFFFFFFFF;
    d.rate = 22050;
    d.volume = 0x7FFF;
    d.flags = 0x10;
    WriteSound(p, e, 1, d);
    auto ds = ReadSounds(p, e);
    CHECK(ds.size() == 2 && ds[1].data == 0x40 && ds[1].rate == 22050 && ds[1].volume == 0x7FFF && ds[1].flags == 0x10 && ds[0].size == 0);
}

int main()
{
    TestInflate();
    TestLzma();
    TestSevenZip();
    TestIsoAndCso();
    TestGameCube();
    TestStreamSource();
    TestPackRoundTrip();
    TestDxtAndCmpr();
    TestSwizzle();
    TestPspTexturesAndConvert();
    TestSound();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
