// LZMA and LZMA2 decoders (pull model: the caller asks for the next n bytes), for disc images the
// player keeps in .7z archives. Written from the public LZMA specification (Igor Pavlov's
// LzmaSpec, public domain); no encoder, no multithreading. Throughput is a few tens of MB/s, which
// is fine for streaming a ~0.5 GB UMD image once.
#pragma once

#include "content/Bytes.h"

#include <memory>

namespace pmr { namespace enh { namespace content {

// Reads a packed stream from a ByteSource range with a small buffer.
class InBuffer
{
public:
    InBuffer(std::shared_ptr<ByteSource> src, uint64_t off, uint64_t size) : m_src(std::move(src)), m_pos(off), m_end(off + size) {}
    bool Byte(uint8_t& b)
    {
        if (m_bufPos == m_bufLen && !Fill())
            return false;
        b = m_buf[m_bufPos++];
        return true;
    }
    uint64_t Remaining() const { return (m_end - m_pos) + (m_bufLen - m_bufPos); }
private:
    bool Fill();
    std::shared_ptr<ByteSource> m_src;
    uint64_t m_pos, m_end;
    uint8_t m_buf[1 << 16];
    size_t m_bufPos = 0, m_bufLen = 0;
};

// Sequential reader interface (a decompressed stream).
class SeqReader
{
public:
    virtual ~SeqReader() {}
    // Up to n bytes; 0 at the end or on error (check Failed()).
    virtual size_t Read(uint8_t* dst, size_t n) = 0;
    virtual bool Failed() const = 0;
    virtual uint64_t Size() const = 0;   // total decoded size if known, else ~0ull
};

class LzmaCore;

// LZMA ("LZMA1", 7z coder 03 01 01): 5 property bytes {lc/lp/pb, u32 dictionary size}.
class LzmaReader : public SeqReader
{
public:
    LzmaReader(std::unique_ptr<InBuffer> in, const uint8_t props[5], uint64_t unpackSize);
    ~LzmaReader() override;
    size_t Read(uint8_t* dst, size_t n) override;
    bool Failed() const override;
    uint64_t Size() const override { return m_size; }
private:
    std::unique_ptr<LzmaCore> m_core;
    uint64_t m_size, m_done = 0;
};

// LZMA2 (7z coder 21): 1 property byte (dictionary size).
class Lzma2Reader : public SeqReader
{
public:
    Lzma2Reader(std::unique_ptr<InBuffer> in, uint8_t prop, uint64_t unpackSize);
    ~Lzma2Reader() override;
    size_t Read(uint8_t* dst, size_t n) override;
    bool Failed() const override { return m_failed; }
    uint64_t Size() const override { return m_size; }
private:
    bool NextChunk();
    std::unique_ptr<InBuffer> m_in;
    std::unique_ptr<LzmaCore> m_core;
    uint64_t m_size, m_done = 0;
    uint32_t m_chunkLeft = 0;
    bool m_chunkLzma = false, m_end = false, m_failed = false, m_needProps = true;
};

// Plain copy (7z coder 00).
class CopyReader : public SeqReader
{
public:
    CopyReader(std::unique_ptr<InBuffer> in, uint64_t size) : m_in(std::move(in)), m_size(size) {}
    size_t Read(uint8_t* dst, size_t n) override;
    bool Failed() const override { return m_failed; }
    uint64_t Size() const override { return m_size; }
private:
    std::unique_ptr<InBuffer> m_in;
    uint64_t m_size, m_done = 0;
    bool m_failed = false;
};

// Decodes a whole ".lzma" (LZMA-alone) buffer: 5 props + u64 size + data. For tests and small blobs.
bool DecodeLzmaAlone(const Bytes& in, Bytes& out);

} } }
