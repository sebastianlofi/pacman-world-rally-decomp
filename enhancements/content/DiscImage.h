// Disc images of the versions the importer reads from, all from the player's own copies:
//
//   PSP UMD     ISO 9660 (.iso), CSO / "CISO" v1 (.cso: deflate blocks), or either inside a .7z
//   PS2 DVD     ISO 9660 (.iso; also inside a .7z)
//   GameCube    raw disc (.iso / .gcm) or CISO (.ciso: block map), FST file system
//
// OpenDisc() detects the container and file system and returns a Disc with a file list. Files are
// read through ByteSources; for a .7z the image is decompressed as a stream, so reading files in
// ascending disc order (ExtractInOrder) is fast and random reads restart the stream.
#pragma once

#include "content/Bytes.h"
#include "content/SevenZip.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

enum class DiscKind { Unknown, Psp, Ps2, GameCube, OtherIso };
const char* DiscKindName(DiscKind k);

// PSP CSO (magic "CISO", header 0x18, u32 index with bit 31 = stored, raw deflate blocks).
class CsoSource : public ByteSource
{
public:
    bool Open(std::shared_ptr<ByteSource> src, std::string* error = nullptr);
    uint64_t Size() const override { return m_total; }
    bool Read(uint64_t off, void* dst, size_t n) override;
private:
    bool LoadBlock(uint32_t block);
    std::shared_ptr<ByteSource> m_src;
    uint64_t m_total = 0;
    uint32_t m_blockSize = 0;
    unsigned m_align = 0;
    std::vector<uint32_t> m_index;
    uint32_t m_cached = 0xFFFFFFFF;
    Bytes m_block, m_tmp;
};

// GameCube CISO (magic "CISO", u32 block size, 0x7FF8-byte block map, data at 0x8000).
class GcCisoSource : public ByteSource
{
public:
    bool Open(std::shared_ptr<ByteSource> src, std::string* error = nullptr);
    uint64_t Size() const override { return m_size; }
    bool Read(uint64_t off, void* dst, size_t n) override;
private:
    std::shared_ptr<ByteSource> m_src;
    uint32_t m_blockSize = 0;
    std::vector<int64_t> m_map;   // block -> index in the file, -1 = absent (reads as zeros)
    uint64_t m_size = 0;
};

// A ByteSource over a sequential stream (a .7z member). Keeps the first `headBytes` cached; any
// other backwards read restarts the stream from the beginning.
class StreamSource : public ByteSource
{
public:
    typedef std::function<std::unique_ptr<SeqReader>()> Factory;
    StreamSource(Factory open, uint64_t size, size_t headBytes = 8u << 20) : m_open(std::move(open)), m_size(size), m_headMax(headBytes) {}
    uint64_t Size() const override { return m_size; }
    bool Read(uint64_t off, void* dst, size_t n) override;
    unsigned Restarts() const { return m_restarts; }
private:
    bool Restart();
    Factory m_open;
    std::unique_ptr<SeqReader> m_r;
    uint64_t m_size, m_pos = 0;
    size_t m_headMax;
    Bytes m_head;
    unsigned m_restarts = 0;
};

struct DiscFile
{
    std::string path;     // "PSP_GAME/USRDIR/CG_L1.xpp", '/' separators, as on the disc
    uint64_t offset = 0;  // byte offset in the image
    uint64_t size = 0;
};

class Disc
{
public:
    DiscKind kind = DiscKind::Unknown;
    std::string gameId;            // PSP UMD id (ULES00705), PS2 boot file (SLUS_213.28), GC id6 (G89EAF)
    std::string container;         // "iso", "cso", "ciso", "7z+iso", ...
    std::vector<DiscFile> files;
    std::shared_ptr<ByteSource> image;

    // Case-insensitive lookup by full path or by file name alone.
    const DiscFile* Find(const std::string& pathOrName) const;
    bool ReadFile(const DiscFile& f, Bytes& out) { return image->ReadRange(f.offset, f.size, out); }
    std::shared_ptr<ByteSource> FileSource(const DiscFile& f) { return std::make_shared<SubSource>(image, f.offset, f.size); }
    // Reads the given files in ascending disc order (one pass over a streamed image).
    bool ExtractInOrder(const std::vector<const DiscFile*>& want, const std::function<bool(const DiscFile&, const Bytes&)>& sink);
};

// Parses an ISO 9660 file system (PSP, PS2) from an image source.
bool ReadIso9660(ByteSource& img, std::vector<DiscFile>& files, std::string* volumeId = nullptr, std::string* systemId = nullptr);
// Parses a GameCube disc (header + FST, big-endian).
bool ReadGameCubeFst(ByteSource& img, std::vector<DiscFile>& files, std::string* gameId = nullptr);

// Opens a disc image or a .7z holding one. On failure returns null and sets `error`.
std::unique_ptr<Disc> OpenDisc(const std::string& path, std::string* error = nullptr);
// The same from an already-open source (`nameHint` is the file name, for the extension).
std::unique_ptr<Disc> OpenDiscSource(std::shared_ptr<ByteSource> src, const std::string& nameHint, std::string* error = nullptr);

} } }
