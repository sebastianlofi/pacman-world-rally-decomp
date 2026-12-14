#include "content/CdImage.h"

#include <cctype>
#include <cstring>
#include <sstream>

namespace pmr { namespace enh { namespace content {

bool RawCdSource::Read(uint64_t off, void* dst, size_t n)
{
    if (off + n > Size())
        return false;
    uint8_t* out = (uint8_t*)dst;
    while (n) {
        uint64_t sector = off / 2048;
        size_t in = (size_t)(off % 2048);
        size_t take = 2048 - in < n ? 2048 - in : n;
        if (!m_src->Read(sector * m_sector + m_data + in, out, take))
            return false;
        out += take;
        off += take;
        n -= take;
    }
    return true;
}

std::shared_ptr<ByteSource> UnwrapRawCd(std::shared_ptr<ByteSource> src, std::string* container)
{
    static const uint8_t sync[12] = { 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0 };
    uint8_t head[16];
    if (src->Size() < 2352 * 17 || !src->Read(0, head, 16) || std::memcmp(head, sync, 12) != 0)
        return src;
    unsigned mode = head[15];
    if (container)
        *container = mode == 2 ? "bin (mode 2)" : "bin (mode 1)";
    return std::make_shared<RawCdSource>(src, 2352, mode == 2 ? 24 : 16);
}

std::string CueDataTrackFile(const std::string& cue)
{
    std::istringstream in(cue);
    std::string line, file;
    while (std::getline(in, line)) {
        size_t p = line.find_first_not_of(" \t");
        if (p == std::string::npos)
            continue;
        std::string upper = line.substr(p);
        for (char& c : upper)
            c = (char)std::toupper((unsigned char)c);
        if (upper.compare(0, 5, "FILE ") == 0) {
            size_t q1 = line.find('"', p), q2 = q1 == std::string::npos ? q1 : line.find('"', q1 + 1);
            if (q1 != std::string::npos && q2 != std::string::npos)
                file = line.substr(q1 + 1, q2 - q1 - 1);
            else {
                std::istringstream w(line.substr(p + 5));
                w >> file;
            }
        } else if (upper.compare(0, 6, "TRACK ") == 0 && (upper.find("MODE1") != std::string::npos || upper.find("MODE2") != std::string::npos)) {
            return file;
        }
    }
    return std::string();
}

} } }
