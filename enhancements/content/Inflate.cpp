#include "content/Inflate.h"

#include <cstring>

namespace pmr { namespace enh { namespace content {

namespace {

struct Huffman
{
    uint16_t count[16];     // codes per length
    uint16_t symbol[320];   // symbols ordered by code
};

struct State
{
    const uint8_t* in;
    size_t inLen;
    size_t pos = 0;
    uint32_t bitBuf = 0;
    int bitCnt = 0;
    bool error = false;
    Bytes* out;
    size_t outStart;
    size_t maxOut;

    int Bits(int need)
    {
        uint32_t v = bitBuf;
        while (bitCnt < need) {
            if (pos >= inLen) {
                error = true;
                return 0;
            }
            v |= (uint32_t)in[pos++] << bitCnt;
            bitCnt += 8;
        }
        bitBuf = v >> need;
        bitCnt -= need;
        return (int)(v & ((1u << need) - 1));
    }

    bool Room(size_t n) const { return maxOut == 0 || out->size() - outStart + n <= maxOut; }
};

int Decode(State& s, const Huffman& h)
{
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; len++) {
        code |= s.Bits(1);
        if (s.error)
            return -1;
        int count = h.count[len];
        if (code - count < first)
            return h.symbol[index + (code - first)];
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -1;
}

// Builds a canonical Huffman table; returns < 0 if over-subscribed. Incomplete codes are allowed
// (as zlib allows them for the single-distance-code case).
int Build(Huffman& h, const uint16_t* lengths, int n)
{
    std::memset(h.count, 0, sizeof(h.count));
    for (int i = 0; i < n; i++)
        h.count[lengths[i]]++;
    if (h.count[0] == n)
        return 0;
    int left = 1;
    for (int len = 1; len < 16; len++) {
        left <<= 1;
        left -= h.count[len];
        if (left < 0)
            return left;
    }
    uint16_t offs[16];
    offs[1] = 0;
    for (int len = 1; len < 15; len++)
        offs[len + 1] = (uint16_t)(offs[len] + h.count[len]);
    for (int i = 0; i < n; i++)
        if (lengths[i])
            h.symbol[offs[lengths[i]]++] = (uint16_t)i;
    return left;
}

const uint16_t kLenBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
const uint16_t kLenExtra[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
const uint16_t kDistBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
const uint16_t kDistExtra[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

bool Codes(State& s, const Huffman& lencode, const Huffman& distcode)
{
    Bytes& out = *s.out;
    for (;;) {
        int sym = Decode(s, lencode);
        if (sym < 0)
            return false;
        if (sym < 256) {
            if (!s.Room(1))
                return false;
            out.push_back((uint8_t)sym);
        } else if (sym == 256) {
            return true;
        } else {
            sym -= 257;
            if (sym >= 29)
                return false;
            int len = kLenBase[sym] + s.Bits(kLenExtra[sym]);
            int dsym = Decode(s, distcode);
            if (dsym < 0 || dsym >= 30)
                return false;
            size_t dist = kDistBase[dsym] + (size_t)s.Bits(kDistExtra[dsym]);
            if (s.error || dist > out.size() - s.outStart || !s.Room((size_t)len))
                return false;
            size_t from = out.size() - dist;
            for (int i = 0; i < len; i++)
                out.push_back(out[from + i]);
        }
    }
}

bool Stored(State& s)
{
    s.bitBuf = 0;
    s.bitCnt = 0;
    if (s.pos + 4 > s.inLen)
        return false;
    unsigned len = s.in[s.pos] | (s.in[s.pos + 1] << 8);
    unsigned nlen = s.in[s.pos + 2] | (s.in[s.pos + 3] << 8);
    s.pos += 4;
    if (len != (~nlen & 0xFFFF) || s.pos + len > s.inLen || !s.Room(len))
        return false;
    s.out->insert(s.out->end(), s.in + s.pos, s.in + s.pos + len);
    s.pos += len;
    return true;
}

struct FixedTables
{
    Huffman lencode, distcode;
    FixedTables()
    {
        uint16_t lengths[288];
        int i = 0;
        for (; i < 144; i++) lengths[i] = 8;
        for (; i < 256; i++) lengths[i] = 9;
        for (; i < 280; i++) lengths[i] = 7;
        for (; i < 288; i++) lengths[i] = 8;
        Build(lencode, lengths, 288);
        for (i = 0; i < 30; i++) lengths[i] = 5;
        Build(distcode, lengths, 30);
    }
};

bool Fixed(State& s)
{
    static const FixedTables t;
    return Codes(s, t.lencode, t.distcode);
}

bool Dynamic(State& s)
{
    static const uint8_t order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    int nlen = s.Bits(5) + 257;
    int ndist = s.Bits(5) + 1;
    int ncode = s.Bits(4) + 4;
    if (s.error || nlen > 286 || ndist > 30)
        return false;
    uint16_t lengths[320];
    int index;
    for (index = 0; index < ncode; index++)
        lengths[order[index]] = (uint16_t)s.Bits(3);
    for (; index < 19; index++)
        lengths[order[index]] = 0;
    Huffman lencode, distcode;
    if (Build(lencode, lengths, 19) != 0)
        return false;
    index = 0;
    while (index < nlen + ndist) {
        int sym = Decode(s, lencode);
        if (sym < 0)
            return false;
        if (sym < 16) {
            lengths[index++] = (uint16_t)sym;
        } else {
            uint16_t len = 0;
            int rep;
            if (sym == 16) {
                if (index == 0)
                    return false;
                len = lengths[index - 1];
                rep = 3 + s.Bits(2);
            } else if (sym == 17) {
                rep = 3 + s.Bits(3);
            } else {
                rep = 11 + s.Bits(7);
            }
            if (index + rep > nlen + ndist)
                return false;
            while (rep--)
                lengths[index++] = len;
        }
    }
    if (lengths[256] == 0)
        return false;
    int err = Build(lencode, lengths, nlen);
    if (err < 0 || (err > 0 && nlen - lencode.count[0] != 1))
        return false;
    err = Build(distcode, lengths + nlen, ndist);
    if (err < 0 || (err > 0 && ndist - distcode.count[0] != 1))
        return false;
    return Codes(s, lencode, distcode);
}

}

bool InflateRaw(const uint8_t* in, size_t inLen, Bytes& out, size_t maxOut, size_t* consumed)
{
    State s;
    s.in = in;
    s.inLen = inLen;
    s.out = &out;
    s.outStart = out.size();
    s.maxOut = maxOut;
    int last;
    do {
        last = s.Bits(1);
        int type = s.Bits(2);
        if (s.error)
            return false;
        bool ok;
        switch (type) {
        case 0: ok = Stored(s); break;
        case 1: ok = Fixed(s); break;
        case 2: ok = Dynamic(s); break;
        default: ok = false; break;
        }
        if (!ok || s.error)
            return false;
    } while (!last);
    if (consumed)
        *consumed = s.pos;
    return true;
}

bool InflateZlib(const uint8_t* in, size_t inLen, Bytes& out, size_t maxOut)
{
    if (inLen < 2 || (in[0] & 0x0F) != 8 || ((in[0] << 8) | in[1]) % 31 != 0 || (in[1] & 0x20))
        return false;
    return InflateRaw(in + 2, inLen - 2, out, maxOut);
}

} } }
