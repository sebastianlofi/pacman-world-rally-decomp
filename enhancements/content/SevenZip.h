// Minimal .7z archive reader: lists the files and streams one of them out. Supports what disc
// image archives use: one coder per folder (LZMA, LZMA2 or Copy), solid or not, plain or
// LZMA-encoded headers. Not supported (reported as such): filters / multi-coder chains (BCJ,
// Delta), PPMd, BZip2, Deflate, encryption.
#pragma once

#include "content/Bytes.h"
#include "content/Lzma.h"

#include <memory>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

class SevenZipArchive
{
public:
    struct File
    {
        std::string name;      // UTF-8, '/' separators
        uint64_t size = 0;
        bool isDir = false;
        bool hasStream = false;
        int folder = -1;       // folder (solid block) holding the data
        uint64_t offsetInFolder = 0;
        uint32_t crc = 0;
        bool hasCrc = false;
    };

    bool Open(std::shared_ptr<ByteSource> src);
    const std::vector<File>& Files() const { return m_files; }
    const std::string& Error() const { return m_error; }

    // Sequential reader for one file's bytes (decodes its folder from the start, skipping what
    // comes before the file in a solid block). Null on error / unsupported coder.
    std::unique_ptr<SeqReader> OpenFile(size_t index);
    // Sequential reader over a whole folder (solid block), from its start: reading several files
    // of one folder in offsetInFolder order decodes the block once. Null on error.
    std::unique_ptr<SeqReader> OpenFolder(int folder);
    size_t FolderCount() const { return m_main.folders.size(); }

private:
    struct Coder
    {
        Bytes id;
        Bytes props;
        uint32_t numIn = 1, numOut = 1;
    };
    struct Folder
    {
        std::vector<Coder> coders;
        std::vector<uint64_t> unpackSizes;
        uint64_t packOffset = 0;      // absolute offset of the first packed stream
        uint64_t packSize = 0;
        uint32_t numPackStreams = 1;
        uint32_t firstPackStream = 0;
        uint32_t numSubStreams = 1;
    };
    struct StreamsInfo
    {
        uint64_t packPos = 0;
        std::vector<uint64_t> packSizes;
        std::vector<Folder> folders;
        std::vector<uint64_t> subSizes;
        std::vector<uint32_t> subCrcs;
        std::vector<bool> subHasCrc;
    };
    bool ReadStreamsInfo(const uint8_t*& p, const uint8_t* end, StreamsInfo& si);
    bool ReadHeader(const uint8_t* p, const uint8_t* end);
    std::unique_ptr<SeqReader> FolderReader(const Folder& f);
    bool Fail(const char* msg) { m_error = msg; return false; }

    std::shared_ptr<ByteSource> m_src;
    StreamsInfo m_main;
    std::vector<File> m_files;
    std::string m_error;
};

// Skips `n` bytes of a sequential reader. False on error / early end.
bool SkipBytes(SeqReader& r, uint64_t n);

// Wraps a sub-range of a SeqReader (a file inside a solid folder).
class LimitedReader : public SeqReader
{
public:
    LimitedReader(std::unique_ptr<SeqReader> inner, uint64_t size) : m_inner(std::move(inner)), m_size(size) {}
    size_t Read(uint8_t* dst, size_t n) override;
    bool Failed() const override { return m_inner->Failed() || m_short; }
    uint64_t Size() const override { return m_size; }
private:
    std::unique_ptr<SeqReader> m_inner;
    uint64_t m_size, m_done = 0;
    bool m_short = false;
};

} } }
