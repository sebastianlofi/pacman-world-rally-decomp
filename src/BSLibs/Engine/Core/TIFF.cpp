#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/GfxTypes.h"   // Gfx::PixelType
#include "pmr/ViewSize.h"
#include <string.h>
#include <stdlib.h>

int File_Write(int file, int size, const void* data);
bool File_Seek(int file, int pos, char whence);
int File_Tell(int file);
int FloatToInt(float f);

inline void* operator new(size_t, void* p) { return p; }

class TIFF
{
public:
    enum Tag
    {
        TAG_IMAGEWIDTH = 0x100,
        TAG_IMAGELENGTH = 0x101,
        TAG_BITSPERSAMPLE = 0x102,
        TAG_PHOTOMETRIC = 0x106,
        TAG_STRIPOFFSETS = 0x111,
        TAG_SAMPLESPERPIXEL = 0x115,
        TAG_ROWSPERSTRIP = 0x116,
        TAG_STRIPBYTECOUNTS = 0x117,
        TAG_XRESOLUTION = 0x11A,
        TAG_YRESOLUTION = 0x11B,
        TAG_COLORMAP = 0x140,
        TAG_SUBIFDS = 0x14A,
        TAG_NUMBEROFINKS = 0x14E,
        TAG_EXTRASAMPLES = 0x152,
        TAG_INDEXED = 0x15A
    };
    enum Type { BYTE = 1, ASCII, SHORT, LONG, RATIONAL, SBYTE, UNDEFINED, SSHORT, SLONG, SRATIONAL, FLOAT, DOUBLE, IFD };
    struct Rational { u32 m_num; u32 m_den; };
    struct Block;

    struct Entry
    {
        u16 m_tag;
        u16 m_type;
        u32 m_count;
        union {
            u32 m_size;
            u32 m_value;
        };
    };
    // A directory entry in the writer's list (sorted by tag); its values follow it (Data()), and for a block
    // the Block record follows the values.
    struct EntryLink : Entry
    {
        EntryLink* m_prev;
        EntryLink* m_next;
        Block* m_block;
        EntryLink(u16 type, u32 count, u32 size) { m_type = type; m_count = count; m_size = size; }
        u32* Data() { return (u32*)(this + 1); }
    };
    struct BlockData { const void* m_data; u32 m_size; };
    struct Block
    {
        u32 m_offset;
        int m_count;
        EntryLink* m_entry;
        void* m_values;
        BlockData m_data[1];
        void AddData(const void* data, unsigned int size);
    };
    template <class T> struct Value { T m_v; };
    template <class T> struct EntryOf : EntryLink, Value<T>
    {
        EntryOf(u16 type, u32 count) : EntryLink(type, count, sizeof(T)) {}
    };

    TIFF();
    TIFF(void* pool);
    ~TIFF();
    void* AddEntry(Tag tag, Type type, unsigned int count);
    Block* AddBlock(Tag tag, Type type, unsigned int count);
    void AddSubImage(TIFF& sub, unsigned int count);
    void WriteImage(int file);
    void CreateImage(int file, const void* pixels, unsigned int w, unsigned int h, Gfx::PixelType type, float aspect,
                     float res);
    void CreateImage(int file, const void* pixels, const Color* palette, unsigned int w, unsigned int h,
                     Gfx::PixelType type, float aspect, float res);

private:
    void Init_();
    EntryLink* AllocEntry_(u16 tag, u32 size);
    __declspec(noinline) void DestroyIFD_();
    static u32 UpdateOffsets_(EntryLink* e, unsigned int offset);
    static __declspec(noinline) void WriteBlock_(int file, const EntryLink* e);
    void WriteIFD_(int file);
    template <class T> Value<T>* AddEntry_(Tag tag, Type type, unsigned int count)
    {
        return new (AllocEntry_(tag, sizeof(T) * count)) EntryOf<T>(type, count);
    }

    void* m_pool;
    void* m_cursor;
    EntryLink* m_entries;
    u16 m_count;
    u32 m_nextOffset;
    TIFF* m_subImage;
    u32 m_subOffset;
};
PMR_VIEW_SIZE_CHECK(TIFF, PMR_SIZEOF_TIFF)

// FUNCTION: PMR 0x0049F480 // PSP: TIFF::Init_()
void TIFF::Init_()
{
    m_pool = 0;
    m_cursor = 0;
    m_entries = 0;
    m_count = 0;
    m_nextOffset = 0;
    m_subImage = 0;
    m_subOffset = 0;
}

// FUNCTION: PMR 0x0049F4A0 // PSP: TIFF::AllocEntry_(unsigned short, unsigned int)
TIFF::EntryLink* TIFF::AllocEntry_(u16 tag, u32 size)
{
    EntryLink* e;
    if (m_pool)
    {
        e = (EntryLink*)m_cursor;
        m_cursor = (u8*)e + ((size + 0x27) & ~0xF);
    }
    else
        e = (EntryLink*)malloc(((size + 0xF) & ~0xF) + 0x18);
    m_count++;
    e->m_tag = tag;
    e->m_block = 0;
    ((u32*)&e->m_block)[(size + 3) >> 2] = 0;   // the last value word
    EntryLink* prev = 0;
    EntryLink* cur = m_entries;
    while (cur && cur->m_tag < tag)
    {
        prev = cur;
        cur = cur->m_next;
    }
    e->m_prev = prev;
    if (prev)
        prev->m_next = e;
    e->m_next = cur;
    if (cur)
        cur->m_prev = e;
    if (!prev)
        m_entries = e;
    return e;
}

// FUNCTION: PMR 0x0049F530 // PSP: TIFF::DestroyIFD_()
void TIFF::DestroyIFD_()
{
    if (!m_pool)
    {
        while (m_entries)
        {
            EntryLink* next = m_entries->m_next;
            free(m_entries);
            m_entries = next;
        }
    }
    m_cursor = m_pool;
    m_entries = 0;
    m_count = 0;
    if (m_subImage)
    {
        m_subImage->m_nextOffset = m_subOffset;
        m_subImage = 0;
        m_subOffset = 0;
    }
}

// FUNCTION: PMR 0x0049F580 // PSP: static TIFF::UpdateOffsets_(TIFF::EntryLink*, unsigned int)
u32 TIFF::UpdateOffsets_(EntryLink* e, unsigned int offset)
{
    if (e->m_size == 4)
    {
        u32* p = e->Data();
        for (u32 n = e->m_count; n; n--)
            *p++ += offset;
        return e->m_block->m_offset + offset;
    }
    else
    {
        u16* p = (u16*)e->Data();
        for (u32 n = e->m_count; n; n--)
            *p++ += (u16)offset;
        return e->m_block->m_offset + offset;
    }
}

// FUNCTION: PMR 0x0049F5D0 // PSP: static TIFF::WriteBlock_(int, const TIFF::EntryLink*)
void TIFF::WriteBlock_(int file, const EntryLink* e)
{
    Block* b = e->m_block;
    BlockData* d = b->m_data;
    for (u32 n = b->m_count; n != 0; n--)
    {
        File_Write(file, (d->m_size + 3) & ~3, d->m_data);
        d++;
    }
}

// FUNCTION: PMR 0x0049F620 // PSP: TIFF::WriteIFD_(int)
void TIFF::WriteIFD_(int file)
{
    Entry rec;
    File_Write(file, 2, &m_count);
    EntryLink* e = m_entries;
    u32 ofs = (File_Tell(file) + m_count * 12 + 7) & ~3;
    for (; e; e = e->m_next)
    {
        rec = *e;
        u32 size = rec.m_count * rec.m_size;
        if (size <= 4)
        {
            if (e->m_block)
            {
                u32 n = e->m_count;
                if (e->m_size == 4)
                {
                    u32* p = e->Data();
                    for (; n; n--)
                        *p++ += ofs;
                    ofs += e->m_block->m_offset;
                }
                else
                {
                    u16* p = (u16*)e->Data();
                    for (; n; n--)
                        *p++ += (u16)ofs;
                    ofs += e->m_block->m_offset;
                }
            }
            else if (e->m_tag == TAG_SUBIFDS && m_subImage)
                m_subImage->m_subOffset = File_Tell(file) + 8;
            rec.m_value = e->Data()[0];
        }
        else
        {
            rec.m_value = ofs;
            if (e->m_tag == TAG_SUBIFDS && m_subImage)
                m_subImage->m_subOffset = ofs;
            ofs = (size + ofs + 3) & ~3;
        }
        File_Write(file, 12, &rec);
    }
    u32 next = 0;
    m_nextOffset = File_Tell(file);
    File_Write(file, 4, &next);
    for (e = m_entries; e; e = e->m_next)
    {
        u32 elem = e->m_size;
        u32 n = e->m_count;
        u32 size = n * elem;
        if (e->m_block)
        {
            if (size <= 4)
            {
                WriteBlock_(file, e);
                e->m_block = 0;
            }
            else
            {
                if (elem == 4)
                {
                    u32* p = e->Data();
                    for (; n; n--)
                        *p++ += ofs;
                    ofs += e->m_block->m_offset;
                }
                else
                {
                    u16* p = (u16*)e->Data();
                    for (; n; n--)
                        *p++ += (u16)ofs;
                    ofs += e->m_block->m_offset;
                }
                File_Write(file, (size + 3) & ~3, e->Data());
            }
        }
        else if (size > 4)
            File_Write(file, (size + 3) & ~3, e->Data());
    }
    for (e = m_entries; e; e = e->m_next)
    {
        if (e->m_block)
            WriteBlock_(file, e);
    }
    DestroyIFD_();
}

// FUNCTION: PMR 0x0049F810 // PSP: TIFF::AddEntry(TIFF::Tag, TIFF::Type, unsigned int)
void* TIFF::AddEntry(Tag tag, Type type, unsigned int count)
{
    if (!count)
        return 0;
    u32 size;
    switch (type)
    {
    case BYTE:
    case ASCII:
    case SBYTE:
    case UNDEFINED:
        size = 1;
        break;
    case SHORT:
    case SSHORT:
        size = 2;
        break;
    case LONG:
    case SLONG:
    case FLOAT:
    case IFD:
        size = 4;
        break;
    case RATIONAL:
    case SRATIONAL:
    case DOUBLE:
        size = 8;
        break;
    default:
        return 0;
    }
    EntryLink* e = AllocEntry_(tag, size * count);
    if (e)
    {
        e->m_type = type;
        e->m_count = count;
        e->m_size = size;
        return e->Data();
    }
    return 0;
}

// FUNCTION: PMR 0x0049F8B0 // PSP: TIFF::AddBlock(TIFF::Tag, TIFF::Type, unsigned int)
TIFF::Block* TIFF::AddBlock(Tag tag, Type type, unsigned int count)
{
    if (!count)
        return 0;
    u32 size;
    switch (type)
    {
    case SHORT:
        size = 2;
        break;
    case LONG:
        size = 4;
        break;
    default:
        return 0;
    }
    EntryLink* e = AllocEntry_(tag, (size + 8) * count + 0x10);
    if (e)
    {
        e->m_type = type;
        e->m_count = count;
        e->m_size = size;
        e->m_block = (Block*)&e->Data()[(size * count + 3) >> 2];
        e->m_block->m_offset = 0;
        e->m_block->m_count = 0;
        e->m_block->m_entry = e;
        e->m_block->m_values = e->Data();
        return e->m_block;
    }
    return 0;
}

// FUNCTION: PMR 0x0049F940 // PSP: TIFF::AddSubImage(TIFF&, unsigned int)
void TIFF::AddSubImage(TIFF& sub, unsigned int count)
{
    memset(AddEntry(TAG_SUBIFDS, IFD, count), 0, count * 4);
    m_subImage = &sub;
}

// FUNCTION: PMR 0x0049F9A0 // PSP: TIFF::Block::AddData(const void*, unsigned int)
void TIFF::Block::AddData(const void* data, unsigned int size)
{
    if (m_count < (int)m_entry->m_count)
    {
        if (m_entry->m_size == 4)
            ((u32*)m_values)[m_count] = m_offset;
        else
            ((u16*)m_values)[m_count] = (u16)m_offset;
        m_data[m_count].m_data = data;
        m_data[m_count].m_size = size;
        m_offset += (size + 3) & ~3;
        m_count++;
    }
}

// FUNCTION: PMR 0x0049F9F0 // PSP: TIFF::WriteImage(int)
void TIFF::WriteImage(int file)
{
    struct Header { u16 m_byteOrder; u16 m_version; u32 m_firstIFD; };
    u32 pos;
    if (m_nextOffset == 0) {
        Header h;
        h.m_byteOrder = 0x4949;   // "II"
        h.m_version = 42;
        h.m_firstIFD = 10;
        File_Write(file, 8, &h);
        pos = 0;
        File_Write(file, 2, &pos);
    } else {
        pos = File_Tell(file) + 2;
        File_Seek(file, m_nextOffset, 0);
        File_Write(file, 4, &pos);
        if (m_subOffset) {
            if (m_subOffset != m_nextOffset) {
                File_Seek(file, m_subOffset, 0);
                File_Write(file, 4, &pos);
            }
            m_subOffset += 4;
        }
        File_Seek(file, pos, 0);
    }
    WriteIFD_(file);
}

// FUNCTION: PMR 0x0049FAC0 // PSP: TIFF::TIFF()
TIFF::TIFF()
{
    Init_();
}

// FUNCTION: PMR 0x0049FAE0 // PSP: TIFF::TIFF(void*)
TIFF::TIFF(void* pool)
{
    Init_();
    m_cursor = pool;
    m_pool = pool;
}

// FUNCTION: PMR 0x0049FB00 // PSP: TIFF::~TIFF()
TIFF::~TIFF()
{
    DestroyIFD_();
}

// FUNCTION: PMR 0x0049FB10 // PSP: TIFF::CreateImage(int, const void*, unsigned int, unsigned int, Gfx::PixelType, float, float)
void TIFF::CreateImage(int file, const void* pixels, unsigned int w, unsigned int h, Gfx::PixelType type,
                       float aspect, float res)
{
    u32 depth = type & 0x3f;
    AddEntry_<u32>(TAG_IMAGEWIDTH, LONG, 1)->m_v = w;
    AddEntry_<u32>(TAG_IMAGELENGTH, LONG, 1)->m_v = h;
    Rational* r = &AddEntry_<Rational>(TAG_XRESOLUTION, RATIONAL, 1)->m_v;
    r->m_num = FloatToInt((float)w * aspect * 1024.0f);
    float yres = res * 1024.0f;
    r->m_den = FloatToInt(yres);
    r = &AddEntry_<Rational>(TAG_YRESOLUTION, RATIONAL, 1)->m_v;
    r->m_num = FloatToInt((float)h * 1024.0f);
    r->m_den = FloatToInt(yres);
    AddEntry_<u16>(TAG_PHOTOMETRIC, SHORT, 1)->m_v = 2;                 // RGB
    if (depth == 24) {
        AddEntry_<u16>(TAG_SAMPLESPERPIXEL, SHORT, 1)->m_v = 3;
        u16* b = &AddEntry_<u16>(TAG_BITSPERSAMPLE, SHORT, 3)->m_v;
        b[0] = b[1] = b[2] = 8;
    } else {
        AddEntry_<u16>(TAG_SAMPLESPERPIXEL, SHORT, 1)->m_v = 4;
        u16* b = &AddEntry_<u16>(TAG_BITSPERSAMPLE, SHORT, 4)->m_v;
        b[3] = depth == 32 ? 8 : 1;
        b[0] = b[1] = b[2] = 8;
        AddEntry_<u16>(TAG_EXTRASAMPLES, SHORT, 1)->m_v = 2;
    }
    u32 size = (depth >> 3) * w * h;
    AddEntry_<u32>(TAG_ROWSPERSTRIP, LONG, 1)->m_v = h;
    AddEntry_<u32>(TAG_STRIPBYTECOUNTS, LONG, 1)->m_v = size;
    AddBlock(TAG_STRIPOFFSETS, LONG, 1)->AddData(pixels, size);
    WriteImage(file);
}

// FUNCTION: PMR 0x0049FE80 // PSP: TIFF::CreateImage(int, const void*, const Color*, unsigned int, unsigned int, Gfx::PixelType, float, float)
void TIFF::CreateImage(int file, const void* pixels, const Color* palette, unsigned int w, unsigned int h,
                       Gfx::PixelType type, float aspect, float res)
{
    u32 depth = type & 0x3f;
    AddEntry_<u32>(TAG_IMAGEWIDTH, LONG, 1)->m_v = w;
    AddEntry_<u32>(TAG_IMAGELENGTH, LONG, 1)->m_v = h;
    Rational* r = &AddEntry_<Rational>(TAG_XRESOLUTION, RATIONAL, 1)->m_v;
    r->m_num = FloatToInt((float)w * aspect * 1024.0f);
    float yres = res * 1024.0f;
    r->m_den = FloatToInt(yres);
    r = &AddEntry_<Rational>(TAG_YRESOLUTION, RATIONAL, 1)->m_v;
    r->m_num = FloatToInt((float)h * 1024.0f);
    r->m_den = FloatToInt(yres);
    AddEntry_<u16>(TAG_INDEXED, SHORT, 1)->m_v = 1;
    AddEntry_<u16>(TAG_SAMPLESPERPIXEL, SHORT, 1)->m_v = 1;
    AddEntry_<u16>(TAG_BITSPERSAMPLE, SHORT, 1)->m_v = (u16)depth;
    AddEntry_<u16>(TAG_NUMBEROFINKS, SHORT, 1)->m_v = (type & 0x80) ? 4 : 3;
    if (type & 0x80)
        AddEntry_<u16>(TAG_EXTRASAMPLES, SHORT, 1)->m_v = 2;
    u32 n = 3 << depth;
    u16* map = n ? &AddEntry_<u16>(TAG_COLORMAP, SHORT, n)->m_v : 0;
    for (u32 i = 0; i < depth; i++) {
        map[0] = palette->r << 8;
        map[1] = palette->g << 8;
        map[2] = palette->b << 8;
        map += 3;
        if (type & 0x80)
            *map++ = palette->a << 8;
        palette++;
    }
    u32 size = depth * w * h >> 3;
    AddEntry_<u32>(TAG_ROWSPERSTRIP, LONG, 1)->m_v = h;
    AddEntry_<u32>(TAG_STRIPBYTECOUNTS, LONG, 1)->m_v = size;
    AddBlock(TAG_STRIPOFFSETS, LONG, 1)->AddData(pixels, size);
    WriteImage(file);
}
