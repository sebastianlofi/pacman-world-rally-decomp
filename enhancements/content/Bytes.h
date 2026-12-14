// Byte sources for the content importer: files, memory, sub-ranges, and helpers for reading
// little / big-endian words. Everything the importer reads (disc images, archives, packs) goes
// through a ByteSource, so a pack can be parsed from a file on disk, from inside a disc image or
// from a buffer in a unit test alike.
//
// The importer only ever reads the player's own files; it never writes into a game install.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

typedef std::vector<uint8_t> Bytes;

inline uint16_t Le16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
inline uint32_t Le32(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
inline uint64_t Le64(const uint8_t* p) { return (uint64_t)Le32(p) | ((uint64_t)Le32(p + 4) << 32); }
inline uint16_t Be16(const uint8_t* p) { return (uint16_t)((p[0] << 8) | p[1]); }
inline uint32_t Be32(const uint8_t* p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3]; }
inline uint32_t Rd32(const uint8_t* p, bool big) { return big ? Be32(p) : Le32(p); }
inline uint16_t Rd16(const uint8_t* p, bool big) { return big ? Be16(p) : Le16(p); }

inline void PutLe32(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
inline void PutBe32(uint8_t* p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
inline void Put32(uint8_t* p, uint32_t v, bool big) { if (big) PutBe32(p, v); else PutLe32(p, v); }

// Random-access, read-only byte source.
class ByteSource
{
public:
    virtual ~ByteSource() {}
    virtual uint64_t Size() const = 0;
    // Reads exactly n bytes at off; false if out of range or on an I/O / decode error.
    virtual bool Read(uint64_t off, void* dst, size_t n) = 0;

    bool ReadAll(Bytes& out);
    bool ReadRange(uint64_t off, uint64_t n, Bytes& out);
};

class FileSource : public ByteSource
{
public:
    ~FileSource() override;
    bool Open(const std::string& path);
    uint64_t Size() const override { return m_size; }
    bool Read(uint64_t off, void* dst, size_t n) override;
private:
    std::FILE* m_f = nullptr;
    uint64_t m_size = 0;
};

class MemorySource : public ByteSource
{
public:
    MemorySource() {}
    explicit MemorySource(Bytes data) : m_data(std::move(data)) {}
    uint64_t Size() const override { return m_data.size(); }
    bool Read(uint64_t off, void* dst, size_t n) override;
    const Bytes& Data() const { return m_data; }
private:
    Bytes m_data;
};

// A window [off, off + size) of another source (a file inside a disc image).
class SubSource : public ByteSource
{
public:
    SubSource(std::shared_ptr<ByteSource> parent, uint64_t off, uint64_t size) : m_parent(std::move(parent)), m_off(off), m_size(size) {}
    uint64_t Size() const override { return m_size; }
    bool Read(uint64_t off, void* dst, size_t n) override;
private:
    std::shared_ptr<ByteSource> m_parent;
    uint64_t m_off, m_size;
};

bool ReadFileBytes(const std::string& path, Bytes& out);
bool WriteFileBytes(const std::string& path, const Bytes& data);

// CRC-32 (IEEE, as zlib / 7z use).
uint32_t Crc32(const uint8_t* p, size_t n, uint32_t crc = 0);

} } }
