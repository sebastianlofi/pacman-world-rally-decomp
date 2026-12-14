// Raw CD images (.bin / .img with 2352-byte sectors, and the .cue sheet that names them), the
// form a PC disc is often copied in. RawCdSource exposes the 2048-byte user data of each sector,
// so the ISO 9660 reader (DiscImage.h) reads it like a plain .iso.
#pragma once

#include "content/Bytes.h"

#include <memory>
#include <string>

namespace pmr { namespace enh { namespace content {

class RawCdSource : public ByteSource
{
public:
    // `dataOffset` 16 = Mode 1, 24 = Mode 2 Form 1. `sectorSize` 2352 (or 2336 for Mode 2 without sync).
    RawCdSource(std::shared_ptr<ByteSource> src, unsigned sectorSize, unsigned dataOffset)
        : m_src(std::move(src)), m_sector(sectorSize), m_data(dataOffset) {}
    uint64_t Size() const override { return m_src->Size() / m_sector * 2048; }
    bool Read(uint64_t off, void* dst, size_t n) override;
private:
    std::shared_ptr<ByteSource> m_src;
    unsigned m_sector, m_data;
};

// If `src` starts with a CD sync pattern (00 FF x10 00), wraps it in a RawCdSource for its mode
// (read from the first sector header) and returns that; else returns `src` unchanged.
std::shared_ptr<ByteSource> UnwrapRawCd(std::shared_ptr<ByteSource> src, std::string* container = nullptr);

// From a .cue sheet's text: the file name of the first data track (MODE1/2352, MODE2/2352);
// empty if the sheet has none.
std::string CueDataTrackFile(const std::string& cueText);

} } }
