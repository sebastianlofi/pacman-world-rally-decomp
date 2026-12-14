#include "movie/MovieFile.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

namespace pmr { namespace enh { namespace movie {

namespace {

const char kMagic[8] = { 'P', 'M', 'R', 'M', 'O', 'V', 'I', 'E' };

void Put(std::vector<uint8_t>& b, size_t off, uint64_t v, int bytes)
{
    for (int i = 0; i < bytes; i++)
        b[off + (size_t)i] = (uint8_t)(v >> (8 * i));
}

uint64_t Get(const uint8_t* p, int bytes)
{
    uint64_t v = 0;
    for (int i = bytes - 1; i >= 0; i--)
        v = (v << 8) | p[i];
    return v;
}

// Header + index for `pictures` entries; picture data starts right after.
std::vector<uint8_t> HeaderAndIndex(const MovieInfo& info, const std::vector<uint32_t>& sizes, const std::vector<int64_t>& timesUs,
                                    int64_t pcmFrames)
{
    size_t n = sizes.size();
    uint64_t indexOff = kMovieHeaderSize;
    uint64_t dataOff = indexOff + (uint64_t)n * kMovieIndexEntrySize;
    uint64_t pictureBytes = 0;
    for (uint32_t s : sizes)
        pictureBytes += s;
    bool audio = info.audioRate > 0 && info.audioChannels > 0;
    uint64_t audioBytes = audio ? (uint64_t)pcmFrames * (uint64_t)info.audioChannels * 2 : 0;

    std::vector<uint8_t> b((size_t)dataOff, 0);
    std::memcpy(b.data(), kMagic, 8);
    Put(b, 8, kMovieFileVersion, 4);
    Put(b, 12, kMovieHeaderSize, 4);
    Put(b, 16, (uint32_t)info.width, 4);
    Put(b, 20, (uint32_t)info.height, 4);
    Put(b, 24, (uint32_t)info.sarWidth, 2);
    Put(b, 26, (uint32_t)info.sarHeight, 2);
    Put(b, 28, (uint32_t)info.fpsNum, 4);
    Put(b, 32, (uint32_t)info.fpsDen, 4);
    Put(b, 36, (uint32_t)n, 4);
    b[40] = 1;
    b[41] = info.fullRange ? 1 : 0;
    b[42] = audio ? 1 : 0;
    b[43] = audio ? (uint8_t)info.audioChannels : 0;
    Put(b, 44, audio ? (uint32_t)info.audioRate : 0, 4);
    Put(b, 48, (uint64_t)(audio ? info.audioOffsetUs : 0), 8);
    Put(b, 56, audio ? (uint64_t)pcmFrames : 0, 8);
    Put(b, 64, indexOff, 8);
    Put(b, 72, dataOff + pictureBytes, 8);
    Put(b, 80, audioBytes, 8);
    uint64_t off = dataOff;
    for (size_t i = 0; i < n; i++) {
        size_t e = (size_t)indexOff + i * kMovieIndexEntrySize;
        Put(b, e, off, 8);
        Put(b, e + 8, sizes[i], 4);
        Put(b, e + 16, (uint64_t)timesUs[i], 8);
        off += sizes[i];
    }
    return b;
}

void PcmToBytes(const int16_t* pcm, size_t samples, std::vector<uint8_t>& out)
{
    size_t at = out.size();
    out.resize(at + samples * 2);
    for (size_t i = 0; i < samples; i++) {
        out[at + i * 2] = (uint8_t)((uint16_t)pcm[i] & 0xFF);
        out[at + i * 2 + 1] = (uint8_t)((uint16_t)pcm[i] >> 8);
    }
}

bool EqualsNoCase(const std::string& a, const std::string& b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); i++)
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i]))
            return false;
    return true;
}

}

// ---- writing --------------------------------------------------------------------------------

std::vector<uint8_t> WriteMovieFile(const MovieInfo& info, const std::vector<std::vector<uint8_t>>& jpegs,
                                    const std::vector<int64_t>& timesUs, const int16_t* pcm, int64_t pcmFrames)
{
    std::vector<uint32_t> sizes;
    for (const std::vector<uint8_t>& j : jpegs)
        sizes.push_back((uint32_t)j.size());
    std::vector<uint8_t> b = HeaderAndIndex(info, sizes, timesUs, pcmFrames);
    for (const std::vector<uint8_t>& j : jpegs)
        b.insert(b.end(), j.begin(), j.end());
    if (info.audioRate > 0 && info.audioChannels > 0 && pcm)
        PcmToBytes(pcm, (size_t)pcmFrames * (size_t)info.audioChannels, b);
    return b;
}

bool WriteMovieFile(const std::string& path, const MovieInfo& info, const uint8_t* jpegData,
                    const std::vector<std::pair<size_t, size_t>>& jpegs, const std::vector<int64_t>& timesUs,
                    const uint8_t* pcm, size_t pcmBytes, std::string* err)
{
    std::vector<uint32_t> sizes;
    for (const auto& j : jpegs)
        sizes.push_back((uint32_t)j.second);
    bool audio = info.audioRate > 0 && info.audioChannels > 0;
    int64_t frames = audio ? (int64_t)(pcmBytes / (2 * (size_t)info.audioChannels)) : 0;
    std::vector<uint8_t> head = HeaderAndIndex(info, sizes, timesUs, frames);
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) {
        if (err)
            *err = "cannot write " + path;
        return false;
    }
    bool ok = std::fwrite(head.data(), 1, head.size(), f) == head.size();
    for (const auto& j : jpegs)
        ok = ok && std::fwrite(jpegData + j.first, 1, j.second, f) == j.second;
    size_t audioBytes = (size_t)frames * 2 * (size_t)info.audioChannels;
    if (audio && audioBytes)
        ok = ok && std::fwrite(pcm, 1, audioBytes, f) == audioBytes;   // already 16-bit little-endian
    ok = std::fclose(f) == 0 && ok;
    if (!ok && err)
        *err = "cannot write " + path + " (disk full?)";
    return ok;
}

// ---- reading --------------------------------------------------------------------------------

bool ParseMovieHeader(const uint8_t* p, size_t n, uint64_t fileSize, MovieFileHeader* out, std::string* err)
{
    auto fail = [err](const char* what) {
        if (err)
            *err = what;
        return false;
    };
    if (n < (size_t)kMovieHeaderSize || std::memcmp(p, kMagic, 8) != 0)
        return fail("not a converted movie file");
    if (Get(p + 8, 4) != (uint64_t)kMovieFileVersion)
        return fail("movie file of another version; import the PSP copy again");
    if (Get(p + 12, 4) < (uint64_t)kMovieHeaderSize)
        return fail("movie file header too short");
    MovieFileHeader h;
    h.info.width = (int)Get(p + 16, 4);
    h.info.height = (int)Get(p + 20, 4);
    h.info.sarWidth = (int)Get(p + 24, 2);
    h.info.sarHeight = (int)Get(p + 26, 2);
    h.info.fpsNum = (int)Get(p + 28, 4);
    h.info.fpsDen = (int)Get(p + 32, 4);
    h.pictures = (int)Get(p + 36, 4);
    if (p[40] != 1)
        return fail("movie file: unknown picture codec");
    h.info.fullRange = p[41] != 0;
    if (p[42] > 1)
        return fail("movie file: unknown sound codec");
    h.info.audioChannels = p[42] ? p[43] : 0;
    h.info.audioRate = p[42] ? (int)Get(p + 44, 4) : 0;
    h.info.audioOffsetUs = (int64_t)Get(p + 48, 8);
    h.audioFrames = (int64_t)Get(p + 56, 8);
    h.indexOffset = Get(p + 64, 8);
    h.audioOffset = Get(p + 72, 8);
    h.audioBytes = Get(p + 80, 8);
    if (h.info.width <= 0 || h.info.height <= 0 || h.info.width > 8192 || h.info.height > 8192)
        return fail("movie file: picture size out of range");
    if (h.info.sarWidth <= 0 || h.info.sarHeight <= 0)
        h.info.sarWidth = h.info.sarHeight = 1;
    if (h.info.fpsNum <= 0 || h.info.fpsDen <= 0)
        return fail("movie file: no picture rate");
    if (h.pictures < 0 || h.pictures > 10000000 ||
        h.indexOffset + (uint64_t)h.pictures * kMovieIndexEntrySize > fileSize)
        return fail("movie file: index runs past the end");
    if (h.info.audioRate) {
        if (h.info.audioChannels < 1 || h.info.audioChannels > 8 || h.info.audioRate > 384000 || h.audioFrames < 0 ||
            h.audioBytes != (uint64_t)h.audioFrames * (uint64_t)h.info.audioChannels * 2)
            return fail("movie file: bad sound description");
    } else {
        h.audioFrames = 0;
        h.audioBytes = 0;
        h.info.audioOffsetUs = 0;
    }
    if (h.audioOffset > fileSize || h.audioBytes > fileSize - h.audioOffset)
        return fail("movie file: sound runs past the end");
    *out = h;
    return true;
}

MovieFileDecoder::~MovieFileDecoder()
{
    if (m_file)
        std::fclose(m_file);
}

bool MovieFileDecoder::Open(const std::string& path, std::string* err)
{
    m_file = std::fopen(path.c_str(), "rb");
    if (!m_file) {
        if (err)
            *err = "cannot open " + path;
        return false;
    }
    std::error_code ec;
    uintmax_t size = fs::file_size(path, ec);
    if (ec || size > 0x7FFFFFFFu) {
        if (err)
            *err = ec ? "cannot read " + path : path + " is too large";
        return false;
    }
    m_size = size;
    return Load(err);
}

bool MovieFileDecoder::OpenMemory(std::vector<uint8_t> bytes, std::string* err)
{
    m_mem = std::move(bytes);
    m_inMemory = true;
    m_size = m_mem.size();
    return Load(err);
}

bool MovieFileDecoder::ReadAt(uint64_t off, void* dst, size_t n)
{
    if (off > m_size || n > m_size - off)
        return false;
    if (m_inMemory) {
        if (n)
            std::memcpy(dst, m_mem.data() + off, n);
        return true;
    }
    if (std::fseek(m_file, (long)off, SEEK_SET) != 0)
        return false;
    return std::fread(dst, 1, n, m_file) == n;
}

bool MovieFileDecoder::Load(std::string* err)
{
    uint8_t head[kMovieHeaderSize];
    if (!ReadAt(0, head, sizeof(head))) {
        if (err)
            *err = "not a converted movie file";
        return false;
    }
    if (!ParseMovieHeader(head, sizeof(head), m_size, &m_head, err))
        return false;
    std::vector<uint8_t> idx((size_t)m_head.pictures * kMovieIndexEntrySize);
    if (!ReadAt(m_head.indexOffset, idx.data(), idx.size())) {
        if (err)
            *err = "movie file: cannot read the index";
        return false;
    }
    m_index.resize((size_t)m_head.pictures);
    for (int i = 0; i < m_head.pictures; i++) {
        const uint8_t* e = idx.data() + (size_t)i * kMovieIndexEntrySize;
        MovieFilePicture& p = m_index[(size_t)i];
        p.offset = Get(e, 8);
        p.size = (uint32_t)Get(e + 8, 4);
        p.timeUs = (int64_t)Get(e + 16, 8);
        if (p.offset > m_size || p.size > m_size - p.offset || p.size < 4 || (i > 0 && p.timeUs < m_index[(size_t)i - 1].timeUs)) {
            if (err)
                *err = "movie file: bad index entry " + std::to_string(i);
            return false;
        }
    }
    return true;
}

bool MovieFileDecoder::Fail(const std::string& what)
{
    m_failed = true;
    m_err = what;
    return false;
}

bool MovieFileDecoder::DecodePicture(int i, VideoFrame* out)
{
    if (i < 0 || i >= m_head.pictures)
        return false;
    const MovieFilePicture& p = m_index[(size_t)i];
    m_jpeg.resize(p.size);
    if (!ReadAt(p.offset, m_jpeg.data(), p.size))
        return Fail("movie file: cannot read picture " + std::to_string(i));
    std::string err;
    if (!m_jpegDecoder.Decode(m_jpeg.data(), m_jpeg.size(), &m_image, &err))
        return Fail("picture " + std::to_string(i) + ": " + err);
    const MovieInfo& info = m_head.info;
    if (m_image.width != info.width || m_image.height != info.height)
        return Fail("picture " + std::to_string(i) + " has another size than the movie");
    const JpegImage::Plane& y = m_image.planes[0];
    if (y.h != m_image.hmax || y.v != m_image.vmax)
        return Fail("picture " + std::to_string(i) + ": luma is not at full resolution");

    VideoFrame f;
    f.width = info.width;
    f.height = info.height;
    f.y = y.data.data();
    f.strideY = y.stride;
    f.fullRange = info.fullRange;
    f.timeUs = p.timeUs;
    int cw = (info.width + 1) / 2, ch = (info.height + 1) / 2;
    if (m_image.components == 3 && m_image.planes[1].h * 2 == y.h && m_image.planes[1].v * 2 == y.v &&
        m_image.planes[2].h * 2 == y.h && m_image.planes[2].v * 2 == y.v) {
        // 4:2:0 as stored (the converter's output).
        f.u = m_image.planes[1].data.data();
        f.v = m_image.planes[2].data.data();
        f.strideU = m_image.planes[1].stride;
        f.strideV = m_image.planes[2].stride;
    } else {
        m_u.resize((size_t)cw * ch);
        m_v.resize((size_t)cw * ch);
        if (m_image.components == 1) {
            std::fill(m_u.begin(), m_u.end(), (uint8_t)128);
            std::fill(m_v.begin(), m_v.end(), (uint8_t)128);
        } else {
            // Average the chroma samples that cover each 2x2 luma square.
            for (int c = 1; c <= 2; c++) {
                const JpegImage::Plane& s = m_image.planes[c];
                uint8_t* d = c == 1 ? m_u.data() : m_v.data();
                int rx = y.h / s.h, ry = y.v / s.v;          // 1 or 2
                int nx = 2 / rx, ny = 2 / ry;                 // source samples per output sample
                for (int oy = 0; oy < ch; oy++)
                    for (int ox = 0; ox < cw; ox++) {
                        int sum = 0;
                        for (int j = 0; j < ny; j++)
                            for (int k = 0; k < nx; k++) {
                                int sx = std::min(ox * nx + k, s.width - 1), sy = std::min(oy * ny + j, s.height - 1);
                                sum += s.data[(size_t)sy * s.stride + sx];
                            }
                        d[(size_t)oy * cw + ox] = (uint8_t)((sum + nx * ny / 2) / (nx * ny));
                    }
            }
        }
        f.u = m_u.data();
        f.v = m_v.data();
        f.strideU = f.strideV = cw;
    }
    *out = f;
    return true;
}

bool MovieFileDecoder::NextFrame(VideoFrame* out)
{
    if (m_failed || m_next >= m_head.pictures)
        return false;
    if (!DecodePicture(m_next, out))
        return false;
    m_next++;
    return true;
}

int MovieFileDecoder::ReadAudio(int16_t* out, int frames)
{
    if (m_failed || !m_head.info.audioRate || frames <= 0)
        return 0;
    int64_t left = m_head.audioFrames - m_audioPos;
    int n = (int)std::min<int64_t>(frames, left);
    if (n <= 0)
        return 0;
    int ch = m_head.info.audioChannels;
    m_pcmBytes.resize((size_t)n * ch * 2);
    if (!ReadAt(m_head.audioOffset + (uint64_t)m_audioPos * ch * 2, m_pcmBytes.data(), m_pcmBytes.size())) {
        Fail("movie file: cannot read the sound");
        return 0;
    }
    for (size_t i = 0; i < (size_t)n * ch; i++)
        out[i] = (int16_t)(uint16_t)(m_pcmBytes[i * 2] | (m_pcmBytes[i * 2 + 1] << 8));
    m_audioPos += n;
    return n;
}

// ---- installed movies -------------------------------------------------------------------------

std::unique_ptr<IMovieDecoder> OpenInstalledMovie(const std::string& movieDir, const std::string& name, std::string* err)
{
    std::error_code ec;
    std::string want = name + kMovieFileExtension;
    for (fs::directory_iterator it(movieDir, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || !EqualsNoCase(it->path().filename().string(), want))
            continue;
        std::unique_ptr<MovieFileDecoder> d(new MovieFileDecoder());
        if (!d->Open(it->path().string(), err))
            return nullptr;
        return std::unique_ptr<IMovieDecoder>(d.release());
    }
    if (err)
        *err = "no movie " + want + " in " + movieDir;
    return nullptr;
}

MovieOpener InstalledMovieOpener(const std::string& movieDir)
{
    return [movieDir](const std::string& name) { return OpenInstalledMovie(movieDir, name); };
}

} } }
