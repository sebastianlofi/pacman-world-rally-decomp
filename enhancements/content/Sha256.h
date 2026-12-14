// SHA-256 (FIPS 180-4), used to identify the player's files against the known retail versions
// (import/KnownReleases.cpp) and to record what was imported in the manifest.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace pmr { namespace enh { namespace content {

class Sha256
{
public:
    Sha256() { Reset(); }
    void Reset();
    void Update(const void* data, size_t n);
    void Final(uint8_t out[32]);
    std::string FinalHex();   // lower-case hex

    static std::string Hex(const void* data, size_t n);

private:
    void Block(const uint8_t* p);
    uint32_t m_h[8];
    uint8_t m_buf[64];
    uint64_t m_len;
    size_t m_fill;
};

} } }
