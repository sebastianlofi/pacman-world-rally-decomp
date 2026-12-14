#include "content/Bytes.h"

#include <cstring>

namespace pmr { namespace enh { namespace content {

bool ByteSource::ReadAll(Bytes& out)
{
    return ReadRange(0, Size(), out);
}

bool ByteSource::ReadRange(uint64_t off, uint64_t n, Bytes& out)
{
    if (off > Size() || n > Size() - off || n > (uint64_t)SIZE_MAX)
        return false;
    out.resize((size_t)n);
    return n == 0 || Read(off, out.data(), (size_t)n);
}

FileSource::~FileSource()
{
    if (m_f)
        std::fclose(m_f);
}

static int Seek64(std::FILE* f, uint64_t off)
{
#if defined(_WIN32)
    return _fseeki64(f, (long long)off, SEEK_SET);
#else
    return fseeko(f, (off_t)off, SEEK_SET);
#endif
}

bool FileSource::Open(const std::string& path)
{
    if (m_f)
        std::fclose(m_f);
    m_f = std::fopen(path.c_str(), "rb");
    if (!m_f)
        return false;
#if defined(_WIN32)
    _fseeki64(m_f, 0, SEEK_END);
    m_size = (uint64_t)_ftelli64(m_f);
#else
    fseeko(m_f, 0, SEEK_END);
    m_size = (uint64_t)ftello(m_f);
#endif
    return true;
}

bool FileSource::Read(uint64_t off, void* dst, size_t n)
{
    if (!m_f || off > m_size || n > m_size - off)
        return false;
    if (n == 0)
        return true;
    if (Seek64(m_f, off) != 0)
        return false;
    return std::fread(dst, 1, n, m_f) == n;
}

bool MemorySource::Read(uint64_t off, void* dst, size_t n)
{
    if (off > m_data.size() || n > m_data.size() - off)
        return false;
    if (n)
        std::memcpy(dst, m_data.data() + off, n);
    return true;
}

bool SubSource::Read(uint64_t off, void* dst, size_t n)
{
    if (off > m_size || n > m_size - off)
        return false;
    return m_parent->Read(m_off + off, dst, n);
}

bool ReadFileBytes(const std::string& path, Bytes& out)
{
    FileSource f;
    return f.Open(path) && f.ReadAll(out);
}

bool WriteFileBytes(const std::string& path, const Bytes& data)
{
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    bool ok = data.empty() || std::fwrite(data.data(), 1, data.size(), f) == data.size();
    return std::fclose(f) == 0 && ok;
}

uint32_t Crc32(const uint8_t* p, size_t n, uint32_t crc)
{
    struct Table
    {
        uint32_t v[256];
        Table()
        {
            for (uint32_t i = 0; i < 256; i++) {
                uint32_t c = i;
                for (int k = 0; k < 8; k++)
                    c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                v[i] = c;
            }
        }
    };
    static const Table t;   // thread-safe initialisation (C++11 statics)
    const uint32_t* table = t.v;
    crc = ~crc;
    for (size_t i = 0; i < n; i++)
        crc = table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} } }
