#include "content/Lzma.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace pmr { namespace enh { namespace content {

bool InBuffer::Fill()
{
    if (m_pos >= m_end)
        return false;
    size_t n = (size_t)std::min<uint64_t>(sizeof(m_buf), m_end - m_pos);
    if (!m_src->Read(m_pos, m_buf, n))
        return false;
    m_pos += n;
    m_bufPos = 0;
    m_bufLen = n;
    return true;
}

typedef uint16_t Prob;
static const int kNumBitModelTotalBits = 11;
static const uint32_t kBitModelTotal = 1u << kNumBitModelTotalBits;
static const int kNumMoveBits = 5;
static const uint32_t kTopValue = 1u << 24;

static void InitProbs(Prob* p, size_t n)
{
    for (size_t i = 0; i < n; i++)
        p[i] = kBitModelTotal >> 1;
}

class LzmaCore
{
public:
    InBuffer* in = nullptr;
    bool error = false;
    bool sawEndMarker = false;

    explicit LzmaCore(uint32_t dictSize)
    {
        if (dictSize < 4096)
            dictSize = 4096;
        m_dict.resize(dictSize);
    }

    void SetLcLpPb(unsigned lc, unsigned lp, unsigned pb)
    {
        m_lc = lc;
        m_lp = lp;
        m_pb = pb;
        m_lit.resize((size_t)0x300 << (lc + lp));
    }

    void ResetState()
    {
        InitProbs(m_lit.data(), m_lit.size());
        InitProbs(m_isMatch, sizeof(m_isMatch) / sizeof(Prob));
        InitProbs(m_isRep, 12);
        InitProbs(m_isRepG0, 12);
        InitProbs(m_isRepG1, 12);
        InitProbs(m_isRepG2, 12);
        InitProbs(m_isRep0Long, sizeof(m_isRep0Long) / sizeof(Prob));
        InitProbs(&m_posSlot[0][0], sizeof(m_posSlot) / sizeof(Prob));
        InitProbs(m_posDecoders, sizeof(m_posDecoders) / sizeof(Prob));
        InitProbs(m_align, 16);
        m_len.Init();
        m_repLen.Init();
        m_state = 0;
        m_rep0 = m_rep1 = m_rep2 = m_rep3 = 0;
        m_pending = 0;
    }

    void ResetDict()
    {
        m_pos = 0;
        m_full = false;
        m_total = 0;
    }

    bool InitRange()
    {
        m_range = 0xFFFFFFFF;
        m_code = 0;
        uint8_t b;
        if (!in->Byte(b) || b != 0)
            return false;
        for (int i = 0; i < 4; i++) {
            if (!in->Byte(b))
                return false;
            m_code = (m_code << 8) | b;
        }
        return m_code != m_range;
    }

    void PutRaw(uint8_t b) { Put(b); }
    bool RangeFinishedOk() const { return m_code == 0; }

    // Decodes up to n bytes into dst (may be null: dictionary only). Stops after `n` bytes; an
    // unfinished match continues on the next call. Returns the count produced.
    size_t Decode(uint8_t* dst, size_t n, bool allowEndMarker)
    {
        size_t done = 0;
        while (done < n && !error && !sawEndMarker) {
            if (m_pending) {
                uint8_t b = Get(m_rep0 + 1);
                Put(b);
                if (dst)
                    dst[done] = b;
                done++;
                m_pending--;
                continue;
            }
            unsigned posState = (unsigned)(m_total & ((1u << m_pb) - 1));
            unsigned s2 = (m_state << 4) + posState;
            if (Bit(m_isMatch[s2]) == 0) {
                uint8_t b = Literal();
                if (dst)
                    dst[done] = b;
                done++;
                continue;
            }
            unsigned len;
            if (Bit(m_isRep[m_state]) != 0) {
                if (m_total == 0) {
                    error = true;
                    break;
                }
                if (Bit(m_isRepG0[m_state]) == 0) {
                    if (Bit(m_isRep0Long[s2]) == 0) {
                        m_state = m_state < 7 ? 9 : 11;
                        uint8_t b = Get(m_rep0 + 1);
                        Put(b);
                        if (dst)
                            dst[done] = b;
                        done++;
                        continue;
                    }
                } else {
                    uint32_t dist;
                    if (Bit(m_isRepG1[m_state]) == 0) {
                        dist = m_rep1;
                    } else {
                        if (Bit(m_isRepG2[m_state]) == 0) {
                            dist = m_rep2;
                        } else {
                            dist = m_rep3;
                            m_rep3 = m_rep2;
                        }
                        m_rep2 = m_rep1;
                    }
                    m_rep1 = m_rep0;
                    m_rep0 = dist;
                }
                len = m_repLen.Decode(*this, posState);
                m_state = m_state < 7 ? 8 : 11;
            } else {
                m_rep3 = m_rep2;
                m_rep2 = m_rep1;
                m_rep1 = m_rep0;
                len = m_len.Decode(*this, posState);
                m_state = m_state < 7 ? 7 : 10;
                m_rep0 = DecodeDistance(len);
                if (m_rep0 == 0xFFFFFFFF) {
                    if (!allowEndMarker || !RangeFinishedOk())
                        error = true;
                    sawEndMarker = true;
                    break;
                }
                if (m_rep0 >= m_dict.size() || (!m_full && m_rep0 >= m_pos)) {
                    error = true;
                    break;
                }
            }
            m_pending = len + 2;
        }
        return done;
    }

private:
    struct LenDecoder
    {
        Prob choice, choice2;
        Prob low[16][8], mid[16][8], high[256];
        void Init()
        {
            choice = choice2 = kBitModelTotal >> 1;
            InitProbs(&low[0][0], 16 * 8);
            InitProbs(&mid[0][0], 16 * 8);
            InitProbs(high, 256);
        }
        unsigned Decode(LzmaCore& c, unsigned posState)
        {
            if (c.Bit(choice) == 0)
                return c.Tree(low[posState], 3);
            if (c.Bit(choice2) == 0)
                return 8 + c.Tree(mid[posState], 3);
            return 16 + c.Tree(high, 8);
        }
    };

    unsigned Bit(Prob& p)
    {
        uint32_t bound = (m_range >> kNumBitModelTotalBits) * p;
        unsigned bit;
        if (m_code < bound) {
            p = (Prob)(p + ((kBitModelTotal - p) >> kNumMoveBits));
            m_range = bound;
            bit = 0;
        } else {
            p = (Prob)(p - (p >> kNumMoveBits));
            m_code -= bound;
            m_range -= bound;
            bit = 1;
        }
        Normalize();
        return bit;
    }

    void Normalize()
    {
        if (m_range < kTopValue) {
            uint8_t b;
            if (!in->Byte(b)) {
                error = true;
                b = 0;
            }
            m_range <<= 8;
            m_code = (m_code << 8) | b;
        }
    }

    uint32_t Direct(unsigned numBits)
    {
        uint32_t res = 0;
        do {
            m_range >>= 1;
            m_code -= m_range;
            uint32_t t = 0u - (m_code >> 31);
            m_code += m_range & t;
            if (m_code == m_range)
                error = true;
            Normalize();
            res <<= 1;
            res += t + 1;
        } while (--numBits);
        return res;
    }

    unsigned Tree(Prob* probs, unsigned numBits)
    {
        unsigned m = 1;
        for (unsigned i = 0; i < numBits; i++)
            m = (m << 1) + Bit(probs[m]);
        return m - (1u << numBits);
    }

    unsigned ReverseTree(Prob* probs, unsigned numBits)
    {
        unsigned m = 1, sym = 0;
        for (unsigned i = 0; i < numBits; i++) {
            unsigned bit = Bit(probs[m]);
            m = (m << 1) + bit;
            sym |= bit << i;
        }
        return sym;
    }

    uint8_t Get(uint32_t dist) const
    {
        size_t d = dist;
        return m_dict[d <= m_pos ? m_pos - d : m_dict.size() - d + m_pos];
    }

    void Put(uint8_t b)
    {
        m_dict[m_pos++] = b;
        m_total++;
        if (m_pos == m_dict.size()) {
            m_pos = 0;
            m_full = true;
        }
    }

    uint8_t Literal()
    {
        unsigned prev = (m_total == 0) ? 0 : Get(1);
        unsigned litState = (unsigned)(((m_total & ((1u << m_lp) - 1)) << m_lc) + (prev >> (8 - m_lc)));
        Prob* probs = &m_lit[(size_t)0x300 * litState];
        unsigned symbol = 1;
        if (m_state >= 7) {
            unsigned matchByte = Get(m_rep0 + 1);
            do {
                unsigned matchBit = (matchByte >> 7) & 1;
                matchByte <<= 1;
                unsigned bit = Bit(probs[((1 + matchBit) << 8) + symbol]);
                symbol = (symbol << 1) | bit;
                if (matchBit != bit)
                    break;
            } while (symbol < 0x100);
        }
        while (symbol < 0x100)
            symbol = (symbol << 1) | Bit(probs[symbol]);
        uint8_t b = (uint8_t)(symbol - 0x100);
        Put(b);
        m_state = m_state < 4 ? 0 : (m_state < 10 ? m_state - 3 : m_state - 6);
        return b;
    }

    uint32_t DecodeDistance(unsigned len)
    {
        unsigned lenState = len > 3 ? 3 : len;
        unsigned posSlot = Tree(m_posSlot[lenState], 6);
        if (posSlot < 4)
            return posSlot;
        unsigned numDirectBits = (posSlot >> 1) - 1;
        uint32_t dist = (2 | (posSlot & 1)) << numDirectBits;
        if (posSlot < 14) {
            dist += ReverseTree(m_posDecoders + dist - posSlot, numDirectBits);
        } else {
            dist += Direct(numDirectBits - 4) << 4;
            dist += ReverseTree(m_align, 4);
        }
        return dist;
    }

    unsigned m_lc = 3, m_lp = 0, m_pb = 2;
    std::vector<Prob> m_lit;
    Prob m_isMatch[12 << 4], m_isRep[12], m_isRepG0[12], m_isRepG1[12], m_isRepG2[12], m_isRep0Long[12 << 4];
    Prob m_posSlot[4][1 << 6];
    Prob m_posDecoders[1 + 128 - 14];   // 1 + kNumFullDistances - kEndPosModelIndex
    Prob m_align[16];
    LenDecoder m_len, m_repLen;
    unsigned m_state = 0;
    uint32_t m_rep0 = 0, m_rep1 = 0, m_rep2 = 0, m_rep3 = 0;
    unsigned m_pending = 0;
    uint32_t m_range = 0, m_code = 0;
    std::vector<uint8_t> m_dict;
    size_t m_pos = 0;
    bool m_full = false;
    uint64_t m_total = 0;
};

// The dictionary never needs to be larger than the whole output.
static uint32_t DictFor(uint32_t dictSize, uint64_t unpackSize)
{
    if (unpackSize != ~0ull && unpackSize < dictSize)
        return (uint32_t)std::max<uint64_t>(unpackSize, 4096);
    return dictSize;
}

LzmaReader::LzmaReader(std::unique_ptr<InBuffer> in, const uint8_t props[5], uint64_t unpackSize) : m_size(unpackSize)
{
    unsigned d = props[0];
    uint32_t dictSize = Le32(props + 1);
    m_core.reset(new LzmaCore(DictFor(dictSize, unpackSize)));
    m_core->in = in.release();
    if (d >= 9 * 5 * 5) {
        m_core->error = true;
        return;
    }
    m_core->SetLcLpPb(d % 9, (d / 9) % 5, d / 45);
    m_core->ResetState();
    m_core->ResetDict();
    if (!m_core->InitRange())
        m_core->error = true;
}

LzmaReader::~LzmaReader()
{
    if (m_core)
        delete m_core->in;
}

bool LzmaReader::Failed() const { return m_core->error; }

size_t LzmaReader::Read(uint8_t* dst, size_t n)
{
    if (m_core->error || m_core->sawEndMarker)
        return 0;
    if (m_size != ~0ull)
        n = (size_t)std::min<uint64_t>(n, m_size - m_done);
    size_t got = m_core->Decode(dst, n, m_size == ~0ull);
    m_done += got;
    return got;
}

Lzma2Reader::Lzma2Reader(std::unique_ptr<InBuffer> in, uint8_t prop, uint64_t unpackSize) : m_in(std::move(in)), m_size(unpackSize)
{
    if (prop > 40) {
        m_failed = true;
        return;
    }
    uint32_t dictSize = prop == 40 ? 0xFFFFFFFF : (2u | (prop & 1u)) << (prop / 2 + 11);
    m_core.reset(new LzmaCore(DictFor(dictSize, unpackSize)));
    m_core->in = m_in.get();
    m_core->ResetDict();
}

Lzma2Reader::~Lzma2Reader() {}

bool Lzma2Reader::NextChunk()
{
    uint8_t c;
    if (!m_in->Byte(c)) {
        m_failed = true;
        return false;
    }
    if (c == 0) {
        m_end = true;
        return false;
    }
    uint8_t b1, b2;
    if (c == 1 || c == 2) {
        if (c == 1)
            m_core->ResetDict();
        if (!m_in->Byte(b1) || !m_in->Byte(b2)) {
            m_failed = true;
            return false;
        }
        m_chunkLeft = ((uint32_t)b1 << 8 | b2) + 1;
        m_chunkLzma = false;
        return true;
    }
    if (c < 0x80) {
        m_failed = true;
        return false;
    }
    uint8_t p1, p2;
    if (!m_in->Byte(b1) || !m_in->Byte(b2) || !m_in->Byte(p1) || !m_in->Byte(p2)) {
        m_failed = true;
        return false;
    }
    m_chunkLeft = (((uint32_t)c & 0x1F) << 16) + ((uint32_t)b1 << 8) + b2 + 1;
    unsigned reset = (c >> 5) & 3;
    if (reset == 3)
        m_core->ResetDict();
    if (reset >= 2) {
        uint8_t pr;
        if (!m_in->Byte(pr) || pr >= 9 * 5 * 5) {
            m_failed = true;
            return false;
        }
        unsigned lc = pr % 9, lp = (pr / 9) % 5, pb = pr / 45;
        if (lc + lp > 4) {
            m_failed = true;
            return false;
        }
        m_core->SetLcLpPb(lc, lp, pb);
        m_needProps = false;
    } else if (m_needProps) {
        m_failed = true;
        return false;
    }
    if (reset >= 1)
        m_core->ResetState();
    m_chunkLzma = true;
    if (!m_core->InitRange()) {
        m_failed = true;
        return false;
    }
    return true;
}

size_t Lzma2Reader::Read(uint8_t* dst, size_t n)
{
    size_t done = 0;
    while (done < n && !m_failed && !m_end) {
        if (m_size != ~0ull && m_done >= m_size)
            break;
        if (m_chunkLeft == 0) {
            if (!NextChunk())
                break;
            continue;
        }
        size_t want = std::min<size_t>(n - done, m_chunkLeft);
        size_t got;
        if (m_chunkLzma) {
            got = m_core->Decode(dst + done, want, false);
            if (m_core->error) {
                m_failed = true;
                break;
            }
        } else {
            got = 0;
            for (; got < want; got++) {
                uint8_t b;
                if (!m_in->Byte(b)) {
                    m_failed = true;
                    break;
                }
                m_core->PutRaw(b);
                dst[done + got] = b;
            }
        }
        m_chunkLeft -= (uint32_t)got;
        done += got;
        m_done += got;
    }
    return done;
}

size_t CopyReader::Read(uint8_t* dst, size_t n)
{
    n = (size_t)std::min<uint64_t>(n, m_size - m_done);
    for (size_t i = 0; i < n; i++)
        if (!m_in->Byte(dst[i])) {
            m_failed = true;
            m_done += i;
            return i;
        }
    m_done += n;
    return n;
}

bool DecodeLzmaAlone(const Bytes& in, Bytes& out)
{
    if (in.size() < 13)
        return false;
    uint64_t size = Le64(in.data() + 5);
    auto src = std::make_shared<MemorySource>(in);
    std::unique_ptr<InBuffer> buf(new InBuffer(src, 13, in.size() - 13));
    LzmaReader r(std::move(buf), in.data(), size);
    out.clear();
    uint8_t tmp[4096];
    for (;;) {
        size_t got = r.Read(tmp, sizeof(tmp));
        if (!got)
            break;
        out.insert(out.end(), tmp, tmp + got);
    }
    return !r.Failed() && (size == ~0ull || out.size() == size);
}

} } }
