// Minimal .zip reader for the importer: lists the members and reads stored or deflated ones
// (the forms download sites use for a copied game folder or a disc image). Zip64 sizes and
// offsets are supported; encryption and other methods are reported as unsupported.
#pragma once

#include "content/Bytes.h"

#include <memory>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

class ZipArchive
{
public:
    struct File
    {
        std::string name;          // as stored, '/' separators
        uint64_t size = 0;         // uncompressed
        uint64_t packedSize = 0;
        uint64_t localOffset = 0;  // local header
        uint16_t method = 0;       // 0 stored, 8 deflate
        uint32_t crc = 0;
        bool isDir = false;
        bool encrypted = false;
    };

    bool Open(std::shared_ptr<ByteSource> src);
    const std::vector<File>& Files() const { return m_files; }
    const std::string& Error() const { return m_error; }

    // A random-access source over one member: a window of the archive for a stored member, the
    // inflated bytes in memory for a deflated one (up to `maxInflate` bytes). Null on error.
    std::shared_ptr<ByteSource> OpenFile(size_t index, uint64_t maxInflate = 512ull << 20);

private:
    bool Fail(const char* msg) { m_error = msg; return false; }
    std::shared_ptr<ByteSource> m_src;
    std::vector<File> m_files;
    std::string m_error;
};

} } }
