#include "content/SevenZip.h"

#include <cstring>

namespace pmr { namespace enh { namespace content {

namespace {

enum
{
    kEnd = 0, kHeader = 1, kArchiveProperties = 2, kAdditionalStreamsInfo = 3, kMainStreamsInfo = 4,
    kFilesInfo = 5, kPackInfo = 6, kUnpackInfo = 7, kSubStreamsInfo = 8, kSize = 9, kCrc = 10,
    kFolder = 11, kCodersUnpackSize = 12, kNumUnpackStream = 13, kEmptyStream = 14, kEmptyFile = 15,
    kName = 17, kEncodedHeader = 23, kDummy = 25
};

struct Cursor
{
    const uint8_t*& p;
    const uint8_t* end;
    bool ok = true;

    uint8_t Byte()
    {
        if (p >= end) {
            ok = false;
            return 0;
        }
        return *p++;
    }
    uint64_t Number()
    {
        uint8_t first = Byte();
        uint8_t mask = 0x80;
        uint64_t value = 0;
        for (int i = 0; i < 8; i++) {
            if ((first & mask) == 0) {
                uint64_t high = first & (mask - 1u);
                value |= high << (8 * i);
                return value;
            }
            value |= (uint64_t)Byte() << (8 * i);
            mask >>= 1;
        }
        return value;
    }
    uint32_t U32()
    {
        if (end - p < 4) {
            ok = false;
            p = end;
            return 0;
        }
        uint32_t v = Le32(p);
        p += 4;
        return v;
    }
    void Skip(uint64_t n)
    {
        if ((uint64_t)(end - p) < n) {
            ok = false;
            p = end;
        } else {
            p += n;
        }
    }
    std::vector<bool> Bits(size_t n)
    {
        std::vector<bool> v(n);
        uint8_t b = 0, mask = 0;
        for (size_t i = 0; i < n; i++) {
            if (!mask) {
                b = Byte();
                mask = 0x80;
            }
            v[i] = (b & mask) != 0;
            mask >>= 1;
        }
        return v;
    }
    // "AllAreDefined" byte, optional bit vector, then a u32 per defined item.
    void Digests(size_t n, std::vector<bool>& defined, std::vector<uint32_t>& crcs)
    {
        uint8_t all = Byte();
        defined = all ? std::vector<bool>(n, true) : Bits(n);
        crcs.assign(n, 0);
        for (size_t i = 0; i < n && ok; i++)
            if (defined[i])
                crcs[i] = U32();
    }
};

std::string Utf16ToUtf8(const uint8_t* p, size_t units)
{
    std::string s;
    for (size_t i = 0; i < units; i++) {
        uint32_t c = Le16(p + 2 * i);
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < units) {
            uint32_t lo = Le16(p + 2 * (i + 1));
            if (lo >= 0xDC00 && lo < 0xE000) {
                c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
                i++;
            }
        }
        if (c == '\\')
            c = '/';
        if (c < 0x80) {
            s += (char)c;
        } else if (c < 0x800) {
            s += (char)(0xC0 | (c >> 6));
            s += (char)(0x80 | (c & 0x3F));
        } else if (c < 0x10000) {
            s += (char)(0xE0 | (c >> 12));
            s += (char)(0x80 | ((c >> 6) & 0x3F));
            s += (char)(0x80 | (c & 0x3F));
        } else {
            s += (char)(0xF0 | (c >> 18));
            s += (char)(0x80 | ((c >> 12) & 0x3F));
            s += (char)(0x80 | ((c >> 6) & 0x3F));
            s += (char)(0x80 | (c & 0x3F));
        }
    }
    return s;
}

}

bool SkipBytes(SeqReader& r, uint64_t n)
{
    uint8_t tmp[1 << 15];
    while (n) {
        size_t want = (size_t)(n < sizeof(tmp) ? n : sizeof(tmp));
        size_t got = r.Read(tmp, want);
        if (!got)
            return false;
        n -= got;
    }
    return !r.Failed();
}

size_t LimitedReader::Read(uint8_t* dst, size_t n)
{
    if (n > m_size - m_done)
        n = (size_t)(m_size - m_done);
    size_t total = 0;
    while (total < n) {
        size_t got = m_inner->Read(dst + total, n - total);
        if (!got) {
            m_short = true;
            break;
        }
        total += got;
    }
    m_done += total;
    return total;
}

bool SevenZipArchive::ReadStreamsInfo(const uint8_t*& p, const uint8_t* end, StreamsInfo& si)
{
    Cursor c{ p, end };
    uint64_t type = c.Number();
    std::vector<bool> folderHasCrc;
    std::vector<uint32_t> folderCrc;
    if (type == kPackInfo) {
        si.packPos = c.Number();
        uint64_t n = c.Number();
        if (n > 1000000)
            return Fail("7z: bad pack stream count");
        si.packSizes.assign((size_t)n, 0);
        for (;;) {
            type = c.Number();
            if (type == kEnd || !c.ok)
                break;
            if (type == kSize) {
                for (auto& s : si.packSizes)
                    s = c.Number();
            } else if (type == kCrc) {
                std::vector<bool> d;
                std::vector<uint32_t> crc;
                c.Digests((size_t)n, d, crc);
            } else {
                return Fail("7z: unexpected pack info property");
            }
        }
        type = c.Number();
    }
    if (type == kUnpackInfo) {
        if (c.Number() != kFolder)
            return Fail("7z: expected folder list");
        uint64_t nf = c.Number();
        if (nf > 1000000 || c.Byte() != 0)
            return Fail("7z: bad folder list");
        si.folders.resize((size_t)nf);
        uint32_t packIndex = 0;
        for (auto& f : si.folders) {
            uint64_t nc = c.Number();
            if (nc == 0 || nc > 64)
                return Fail("7z: bad coder count");
            uint32_t totalIn = 0, totalOut = 0;
            for (uint64_t i = 0; i < nc; i++) {
                Coder cd;
                uint8_t flag = c.Byte();
                if (flag & 0x80)
                    return Fail("7z: alternative coder methods not supported");
                unsigned idSize = flag & 0x0F;
                for (unsigned k = 0; k < idSize; k++)
                    cd.id.push_back(c.Byte());
                if (flag & 0x10) {
                    cd.numIn = (uint32_t)c.Number();
                    cd.numOut = (uint32_t)c.Number();
                }
                if (flag & 0x20) {
                    uint64_t ps = c.Number();
                    if (ps > 1 << 16)
                        return Fail("7z: bad coder properties");
                    for (uint64_t k = 0; k < ps; k++)
                        cd.props.push_back(c.Byte());
                }
                totalIn += cd.numIn;
                totalOut += cd.numOut;
                f.coders.push_back(cd);
            }
            uint32_t bindPairs = totalOut - 1;
            for (uint32_t i = 0; i < bindPairs; i++) {
                c.Number();
                c.Number();
            }
            if (totalIn < bindPairs)
                return Fail("7z: bad bind pairs");
            f.numPackStreams = totalIn - bindPairs;
            if (f.numPackStreams > 1)
                for (uint32_t i = 0; i < f.numPackStreams; i++)
                    c.Number();
            f.firstPackStream = packIndex;
            packIndex += f.numPackStreams;
            f.unpackSizes.assign(totalOut, 0);
        }
        if (c.Number() != kCodersUnpackSize)
            return Fail("7z: expected unpack sizes");
        for (auto& f : si.folders)
            for (auto& s : f.unpackSizes)
                s = c.Number();
        for (;;) {
            type = c.Number();
            if (type == kEnd || !c.ok)
                break;
            if (type == kCrc)
                c.Digests(si.folders.size(), folderHasCrc, folderCrc);
            else
                return Fail("7z: unexpected unpack info property");
        }
        type = c.Number();
    }
    // Pack stream positions.
    uint64_t pos = 32 + si.packPos;
    std::vector<uint64_t> starts;
    for (auto s : si.packSizes) {
        starts.push_back(pos);
        pos += s;
    }
    for (auto& f : si.folders) {
        if (f.firstPackStream >= starts.size())
            return Fail("7z: folder without pack stream");
        f.packOffset = starts[f.firstPackStream];
        f.packSize = si.packSizes[f.firstPackStream];
    }
    // Sub-streams (files inside folders).
    for (auto& f : si.folders)
        f.numSubStreams = 1;
    bool haveSizes = false;
    if (type == kSubStreamsInfo) {
        type = c.Number();
        if (type == kNumUnpackStream) {
            for (auto& f : si.folders)
                f.numSubStreams = (uint32_t)c.Number();
            type = c.Number();
        }
        if (type == kSize) {
            for (auto& f : si.folders) {
                if (f.numSubStreams == 0)
                    continue;
                uint64_t sum = 0;
                for (uint32_t i = 1; i < f.numSubStreams; i++) {
                    uint64_t s = c.Number();
                    si.subSizes.push_back(s);
                    sum += s;
                }
                si.subSizes.push_back(f.unpackSizes.empty() ? 0 : f.unpackSizes.back() - sum);
            }
            haveSizes = true;
            type = c.Number();
        }
        // Streams whose CRC is not already the folder CRC.
        size_t unknown = 0;
        for (size_t i = 0; i < si.folders.size(); i++) {
            uint32_t n = si.folders[i].numSubStreams;
            if (!(n == 1 && i < folderHasCrc.size() && folderHasCrc[i]))
                unknown += n;
        }
        std::vector<bool> d;
        std::vector<uint32_t> crc;
        while (type != kEnd && c.ok) {
            if (type == kCrc)
                c.Digests(unknown, d, crc);
            else
                c.Skip(c.Number());
            type = c.Number();
        }
        size_t k = 0;
        for (size_t i = 0; i < si.folders.size(); i++) {
            uint32_t n = si.folders[i].numSubStreams;
            if (n == 1 && i < folderHasCrc.size() && folderHasCrc[i]) {
                si.subHasCrc.push_back(true);
                si.subCrcs.push_back(folderCrc[i]);
            } else {
                for (uint32_t j = 0; j < n; j++, k++) {
                    si.subHasCrc.push_back(k < d.size() && d[k]);
                    si.subCrcs.push_back(k < crc.size() ? crc[k] : 0);
                }
            }
        }
        type = c.Number();
    }
    if (!haveSizes) {
        for (size_t i = 0; i < si.folders.size(); i++) {
            const Folder& f = si.folders[i];
            for (uint32_t j = 0; j < f.numSubStreams; j++)
                si.subSizes.push_back(f.unpackSizes.empty() ? 0 : f.unpackSizes.back());
        }
    }
    if (si.subHasCrc.empty()) {
        for (size_t i = 0; i < si.folders.size(); i++) {
            bool has = i < folderHasCrc.size() && folderHasCrc[i] && si.folders[i].numSubStreams == 1;
            for (uint32_t j = 0; j < si.folders[i].numSubStreams; j++) {
                si.subHasCrc.push_back(has);
                si.subCrcs.push_back(has ? folderCrc[i] : 0);
            }
        }
    }
    if (type != kEnd || !c.ok)
        return Fail("7z: malformed streams info");
    return true;
}

std::unique_ptr<SeqReader> SevenZipArchive::FolderReader(const Folder& f)
{
    if (f.coders.size() != 1 || f.numPackStreams != 1 || f.unpackSizes.size() != 1) {
        m_error = "7z: coder chains (filters such as BCJ) are not supported";
        return nullptr;
    }
    const Coder& cd = f.coders[0];
    std::unique_ptr<InBuffer> in(new InBuffer(m_src, f.packOffset, f.packSize));
    uint64_t size = f.unpackSizes[0];
    if (cd.id.size() == 1 && cd.id[0] == 0x00)
        return std::unique_ptr<SeqReader>(new CopyReader(std::move(in), size));
    if (cd.id.size() == 3 && cd.id[0] == 3 && cd.id[1] == 1 && cd.id[2] == 1 && cd.props.size() == 5)
        return std::unique_ptr<SeqReader>(new LzmaReader(std::move(in), cd.props.data(), size));
    if (cd.id.size() == 1 && cd.id[0] == 0x21 && cd.props.size() == 1)
        return std::unique_ptr<SeqReader>(new Lzma2Reader(std::move(in), cd.props[0], size));
    m_error = "7z: compression method not supported (only LZMA, LZMA2 and Copy)";
    return nullptr;
}

bool SevenZipArchive::ReadHeader(const uint8_t* p, const uint8_t* end)
{
    Cursor c{ p, end };
    uint64_t type = c.Number();
    if (type == kArchiveProperties) {
        for (;;) {
            uint64_t t = c.Number();
            if (t == kEnd || !c.ok)
                break;
            c.Skip(c.Number());
        }
        type = c.Number();
    }
    if (type == kAdditionalStreamsInfo) {
        StreamsInfo extra;
        if (!ReadStreamsInfo(p, end, extra))
            return false;
        type = c.Number();
    }
    if (type == kMainStreamsInfo) {
        if (!ReadStreamsInfo(p, end, m_main))
            return false;
        type = c.Number();
    }
    if (type == kFilesInfo) {
        uint64_t n = c.Number();
        if (n > 1000000)
            return Fail("7z: bad file count");
        m_files.assign((size_t)n, File());
        std::vector<bool> emptyStream(n, false), emptyFile;
        size_t numEmpty = 0;
        for (;;) {
            uint64_t t = c.Number();
            if (t == kEnd || !c.ok)
                break;
            uint64_t size = c.Number();
            const uint8_t* next = p + size;
            if (size > (uint64_t)(end - p))
                return Fail("7z: bad file property size");
            if (t == kEmptyStream) {
                emptyStream = c.Bits((size_t)n);
                numEmpty = 0;
                for (bool b : emptyStream)
                    numEmpty += b;
            } else if (t == kEmptyFile) {
                emptyFile = c.Bits(numEmpty);
            } else if (t == kName) {
                if (c.Byte() != 0)
                    return Fail("7z: external names not supported");
                for (auto& f : m_files) {
                    const uint8_t* s = p;
                    size_t units = 0;
                    while (s + 1 < next && (s[0] | s[1]))
                        s += 2, units++;
                    f.name = Utf16ToUtf8(p, units);
                    p = s + 2;
                }
            }
            p = next;
        }
        size_t emptyIndex = 0, stream = 0;
        size_t folder = 0;
        uint32_t inFolder = 0;
        uint64_t offset = 0;
        for (size_t i = 0; i < m_files.size(); i++) {
            File& f = m_files[i];
            if (emptyStream[i]) {
                f.isDir = !(emptyIndex < emptyFile.size() && emptyFile[emptyIndex]);
                emptyIndex++;
                continue;
            }
            while (folder < m_main.folders.size() && inFolder >= m_main.folders[folder].numSubStreams) {
                folder++;
                inFolder = 0;
                offset = 0;
            }
            if (folder >= m_main.folders.size() || stream >= m_main.subSizes.size())
                return Fail("7z: more files than streams");
            f.hasStream = true;
            f.folder = (int)folder;
            f.offsetInFolder = offset;
            f.size = m_main.subSizes[stream];
            f.hasCrc = stream < m_main.subHasCrc.size() && m_main.subHasCrc[stream];
            f.crc = stream < m_main.subCrcs.size() ? m_main.subCrcs[stream] : 0;
            offset += f.size;
            inFolder++;
            stream++;
        }
        type = c.Number();
    }
    if (type != kEnd || !c.ok)
        return Fail("7z: malformed header");
    return true;
}

bool SevenZipArchive::Open(std::shared_ptr<ByteSource> src)
{
    m_src = std::move(src);
    m_files.clear();
    m_main = StreamsInfo();
    uint8_t sig[32];
    static const uint8_t kSig[6] = { '7', 'z', 0xBC, 0xAF, 0x27, 0x1C };
    if (!m_src->Read(0, sig, 32) || std::memcmp(sig, kSig, 6) != 0)
        return Fail("not a 7z archive");
    uint64_t nextOff = Le64(sig + 12), nextSize = Le64(sig + 20);
    uint32_t nextCrc = Le32(sig + 28);
    if (nextSize == 0 || nextSize > (64u << 20))
        return Fail("7z: bad header size");
    Bytes hdr;
    if (!m_src->ReadRange(32 + nextOff, nextSize, hdr))
        return Fail("7z: truncated archive");
    if (Crc32(hdr.data(), hdr.size()) != nextCrc)
        return Fail("7z: header CRC mismatch");
    for (int depth = 0; depth < 4; depth++) {
        if (hdr.empty())
            return Fail("7z: empty header");
        if (hdr[0] == kHeader)
            return ReadHeader(hdr.data() + 1, hdr.data() + hdr.size());
        if (hdr[0] != kEncodedHeader)
            return Fail("7z: unknown header type");
        const uint8_t* p = hdr.data() + 1;
        StreamsInfo si;
        if (!ReadStreamsInfo(p, hdr.data() + hdr.size(), si) || si.folders.empty())
            return Fail(m_error.empty() ? "7z: bad encoded header" : m_error.c_str());
        std::unique_ptr<SeqReader> r = FolderReader(si.folders[0]);
        if (!r)
            return false;
        Bytes dec((size_t)si.folders[0].unpackSizes.back());
        size_t got = 0;
        while (got < dec.size()) {
            size_t n = r->Read(dec.data() + got, dec.size() - got);
            if (!n)
                break;
            got += n;
        }
        if (got != dec.size() || r->Failed())
            return Fail("7z: could not decode the header");
        hdr.swap(dec);
    }
    return Fail("7z: header nesting too deep");
}

std::unique_ptr<SeqReader> SevenZipArchive::OpenFile(size_t index)
{
    if (index >= m_files.size() || !m_files[index].hasStream)
        return nullptr;
    const File& f = m_files[index];
    std::unique_ptr<SeqReader> r = FolderReader(m_main.folders[(size_t)f.folder]);
    if (!r)
        return nullptr;
    if (f.offsetInFolder && !SkipBytes(*r, f.offsetInFolder)) {
        m_error = "7z: decode error";
        return nullptr;
    }
    return std::unique_ptr<SeqReader>(new LimitedReader(std::move(r), f.size));
}

std::unique_ptr<SeqReader> SevenZipArchive::OpenFolder(int folder)
{
    if (folder < 0 || (size_t)folder >= m_main.folders.size())
        return nullptr;
    return FolderReader(m_main.folders[(size_t)folder]);
}

} } }
