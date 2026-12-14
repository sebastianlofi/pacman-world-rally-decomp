#include "pmr/types.h"
#include "pmr/Memory.h"
#line 4 "C:\\Projects_PMR\\BSLibs\\Display\\Image_DXTC.cpp"

void* operator new(size_t size, const char* file, int line);

struct DXTCImage {
    u8* m_compBytes;
    u32* m_pixels;
    int m_width;
    int m_height;
};

// FUNCTION: PMR 0x004C33B0
int AllocPixels(DXTCImage* img)
{
    if (img->m_pixels) {
        operator delete[](img->m_pixels);
        img->m_pixels = 0;
    }
    img->m_pixels = (u32*)operator new(img->m_height * img->m_width * 4, __FILE__, 0x68);
    return img->m_pixels != 0;
}

struct Color565 { unsigned nBlue : 5; unsigned nGreen : 6; unsigned nRed : 5; };
struct Color8888 { u8 r, g, b, a; };
struct DXTColBlock { u16 col0; u16 col1; u8 row[4]; };

// FUNCTION: PMR 0x004C3400
void GetColorBlockColors(DXTCImage* img, DXTColBlock* block, Color8888* col0, Color8888* col1,
                         Color8888* col2, Color8888* col3, u16& wrd)
{
    Color565* c = (Color565*)&block->col0;
    col0->a = 0xFF;
    col0->r = c->nRed;
    col0->r <<= 3;
    col0->g = c->nGreen;
    col0->g <<= 2;
    col0->b = c->nBlue;
    col0->b <<= 3;

    c = (Color565*)&block->col1;
    col1->a = 0xFF;
    col1->r = c->nRed;
    col1->r <<= 3;
    col1->g = c->nGreen;
    col1->g <<= 2;
    col1->b = c->nBlue;
    col1->b <<= 3;

    if (block->col0 > block->col1) {
        // four-colour block
        wrd = ((u16)col0->r * 2 + (u16)col1->r) / 3;
        col2->r = (u8)wrd;
        wrd = ((u16)col0->g * 2 + (u16)col1->g) / 3;
        col2->g = (u8)wrd;
        wrd = ((u16)col0->b * 2 + (u16)col1->b) / 3;
        col2->b = (u8)wrd;
        col2->a = 0xFF;

        wrd = ((u16)col0->r + (u16)col1->r * 2) / 3;
        col3->r = (u8)wrd;
        wrd = ((u16)col0->g + (u16)col1->g * 2) / 3;
        col3->g = (u8)wrd;
        wrd = ((u16)col0->b + (u16)col1->b * 2) / 3;
        col3->b = (u8)wrd;
        col3->a = 0xFF;
    } else {
        // three-colour block, colour 3 is transparent
        wrd = ((u16)col0->r + (u16)col1->r) / 2;
        col2->r = (u8)wrd;
        wrd = ((u16)col0->g + (u16)col1->g) / 2;
        col2->g = (u8)wrd;
        wrd = ((u16)col0->b + (u16)col1->b) / 2;
        col2->b = (u8)wrd;
        col2->a = 0xFF;

        col3->r = 0x00;
        col3->g = 0xFF;
        col3->b = 0xFF;
        col3->a = 0x00;
    }
}

// FUNCTION: PMR 0x004C35C0
void DecodeColorBlock(DXTCImage* img, u32* pImPos, DXTColBlock* pColorBlock, int width,
                      u32* col_0, u32* col_1, u32* col_2, u32* col_3)
{
    u32 bits;
    int r, n;

    const u32 masks[] = { 3, 12, 3 << 4, 3 << 6 };
    const int shift[] = { 0, 2, 4, 6 };

    for (r = 0; r < 4; r++, pImPos += width - 4) {
        for (n = 0; n < 4; n++) {
            bits = pColorBlock->row[r] & masks[n];
            bits >>= shift[n];

            switch (bits) {
            case 0:
                *pImPos = *col_0;
                pImPos++;
                break;
            case 1:
                *pImPos = *col_1;
                pImPos++;
                break;
            case 2:
                *pImPos = *col_2;
                pImPos++;
                break;
            case 3:
                *pImPos = *col_3;
                pImPos++;
                break;
            default:
                pImPos++;
                break;
            }
        }
    }
}

// FUNCTION: PMR 0x004C3990
void DecompressDXT1(DXTCImage* img)
{
    u32* pBase = img->m_pixels;
    int xblocks = img->m_width / 4;
    int yblocks = img->m_height / 4;

    int i, j;
    u32* pImPos;
    DXTColBlock* pBlock;
    Color8888 col_0, col_1, col_2, col_3;
    u16 wrd;

    for (j = 0; j < yblocks; j++) {
        pBlock = (DXTColBlock*)((size_t)img->m_compBytes + j * xblocks * 8);
        for (i = 0; i < xblocks; i++, pBlock++) {
            GetColorBlockColors(img, pBlock, &col_0, &col_1, &col_2, &col_3, wrd);
            pImPos = (u32*)((size_t)pBase + i * 16 + (j * 4) * img->m_width * 4);
            DecodeColorBlock(img, pImPos, pBlock, img->m_width, (u32*)&col_0, (u32*)&col_1,
                             (u32*)&col_2, (u32*)&col_3);
        }
    }
}

struct DXTAlphaBlock3BitLinear { u8 alpha0; u8 alpha1; u8 stuff[6]; };

// FUNCTION: PMR 0x004C3690
void DecodeAlpha3BitLinear(DXTCImage* img, u32* pImPos, DXTAlphaBlock3BitLinear* pAlphaBlock,
                           int width, u32 alphazero)
{
    static u8 gBits[4][4];
    static u16 gAlphas[8];
    static Color8888 gACol[4][4];

    gAlphas[0] = pAlphaBlock->alpha0;
    gAlphas[1] = pAlphaBlock->alpha1;

    if (gAlphas[0] > gAlphas[1]) {
        // 8-alpha block
        gAlphas[2] = (6 * gAlphas[0] + gAlphas[1]) / 7;
        gAlphas[3] = (5 * gAlphas[0] + 2 * gAlphas[1]) / 7;
        gAlphas[4] = (4 * gAlphas[0] + 3 * gAlphas[1]) / 7;
        gAlphas[5] = (3 * gAlphas[0] + 4 * gAlphas[1]) / 7;
        gAlphas[6] = (2 * gAlphas[0] + 5 * gAlphas[1]) / 7;
        gAlphas[7] = (gAlphas[0] + 6 * gAlphas[1]) / 7;
    } else {
        // 6-alpha block plus fully transparent and opaque
        gAlphas[2] = (4 * gAlphas[0] + gAlphas[1]) / 5;
        gAlphas[3] = (3 * gAlphas[0] + 2 * gAlphas[1]) / 5;
        gAlphas[4] = (2 * gAlphas[0] + 3 * gAlphas[1]) / 5;
        gAlphas[5] = (gAlphas[0] + 4 * gAlphas[1]) / 5;
        gAlphas[6] = 0;
        gAlphas[7] = 255;
    }

    const u32 mask = 0x00000007;
    u32 bits = *((u32*)&(pAlphaBlock->stuff[0]));
    gBits[0][0] = (u8)(bits & mask);
    bits >>= 3;
    gBits[0][1] = (u8)(bits & mask);
    bits >>= 3;
    gBits[0][2] = (u8)(bits & mask);
    bits >>= 3;
    gBits[0][3] = (u8)(bits & mask);
    bits >>= 3;
    gBits[1][0] = (u8)(bits & mask);
    bits >>= 3;
    gBits[1][1] = (u8)(bits & mask);
    bits >>= 3;
    gBits[1][2] = (u8)(bits & mask);
    bits >>= 3;
    gBits[1][3] = (u8)(bits & mask);

    bits = *((u32*)&(pAlphaBlock->stuff[3]));
    gBits[2][0] = (u8)(bits & mask);
    bits >>= 3;
    gBits[2][1] = (u8)(bits & mask);
    bits >>= 3;
    gBits[2][2] = (u8)(bits & mask);
    bits >>= 3;
    gBits[2][3] = (u8)(bits & mask);
    bits >>= 3;
    gBits[3][0] = (u8)(bits & mask);
    bits >>= 3;
    gBits[3][1] = (u8)(bits & mask);
    bits >>= 3;
    gBits[3][2] = (u8)(bits & mask);
    bits >>= 3;
    gBits[3][3] = (u8)(bits & mask);

    int row, pix;
    for (row = 0; row < 4; row++) {
        for (pix = 0; pix < 4; pix++)
            gACol[row][pix].a = (u8)gAlphas[gBits[row][pix]];
    }

    for (row = 0; row < 4; row++, pImPos += width - 4) {
        for (pix = 0; pix < 4; pix++) {
            *pImPos &= alphazero;
            *pImPos |= *((u32*)&(gACol[row][pix]));
            pImPos++;
        }
    }
}

// FUNCTION: PMR 0x004C3A70
void DecompressDXT5(DXTCImage* img)
{
    u32* pBase = img->m_pixels;
    int xblocks = img->m_width / 4;
    int yblocks = img->m_height / 4;

    int i, j;
    u32* pImPos;
    DXTColBlock* pBlock;
    DXTAlphaBlock3BitLinear* pAlphaBlock;
    Color8888 col_0, col_1, col_2, col_3;
    u16 wrd;

    // all colour bits set, alpha clear: ANDing a pixel with it zeroes the alpha
    col_0.a = 0;
    col_0.r = col_0.g = col_0.b = 0xFF;
    u32 alphazero = *((u32*)&col_0);

    for (j = 0; j < yblocks; j++) {
        // one alpha block and one colour block per 4x4 tile
        pBlock = (DXTColBlock*)((size_t)img->m_compBytes + j * xblocks * 16);
        for (i = 0; i < xblocks; i++, pBlock++) {
            pAlphaBlock = (DXTAlphaBlock3BitLinear*)pBlock;
            pBlock++;
            GetColorBlockColors(img, pBlock, &col_0, &col_1, &col_2, &col_3, wrd);
            pImPos = (u32*)((size_t)pBase + i * 16 + (j * 4) * img->m_width * 4);
            DecodeColorBlock(img, pImPos, pBlock, img->m_width, (u32*)&col_0, (u32*)&col_1,
                             (u32*)&col_2, (u32*)&col_3);
            DecodeAlpha3BitLinear(img, pImPos, pAlphaBlock, img->m_width, alphazero);
        }
    }
}
