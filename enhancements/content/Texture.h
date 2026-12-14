// Texture decoders for every version's pack formats (to straight RGBA8) and the PC encoder.
// Formats: FORMATS.md, "Textures". Decoding follows the code that uploads them:
//   PC   GLTextureSet::Upload 0x004C0200 (0x18 RGB, else RGBA; bit 0x40 = DXT, 0xC5 = DXT5)
//   PSP  Gfx::TextureManager_PSP::_SetTexture 0x000EB964 (CLUT T4 / T8 with an RGBA8888 CLUT,
//        5551, 8888; always swizzled; stride at least 16 bytes)
//   GC   GX CMPR colour plane (+ CMPR alpha plane)
#pragma once

#include "content/Bytes.h"
#include "content/Pack.h"

#include <string>

namespace pmr { namespace enh { namespace content {

struct Image
{
    uint32_t w = 0, h = 0;
    Bytes rgba;   // w * h * 4, rows top-down, straight alpha
};

// Low-level decoders (exposed for tests and the glyph / movie tools).
void DecodeDxt1(const uint8_t* src, uint32_t w, uint32_t h, uint8_t* rgba);
void DecodeDxt5(const uint8_t* src, uint32_t w, uint32_t h, uint8_t* rgba);
size_t DxtSize(uint32_t w, uint32_t h, bool dxt5);
// PSP GE swizzle: 16-byte x 8-row blocks. `rowBytes` is the stride in bytes (multiple of 16),
// `rows` a multiple of 8.
void PspUnswizzle(const uint8_t* src, uint32_t rowBytes, uint32_t rows, uint8_t* dst);
void PspSwizzle(const uint8_t* src, uint32_t rowBytes, uint32_t rows, uint8_t* dst);
void DecodeGcCmpr(const uint8_t* src, uint32_t w, uint32_t h, uint8_t* rgba);

// Byte size of a PSP texture's pixel block for its format and size (0 if unsupported).
size_t PspPixelBytes(uint8_t format, uint32_t w, uint32_t h);

// Decodes texture `index` of an entry. False (with a reason) for unsupported formats or
// out-of-range data.
bool DecodeTexture(const PackFile& pack, const PackFile::Entry& e, const TexDesc& d, Image& out, std::string* error = nullptr);

// Byte size of a PC texture's pixel data (base level plus stored mips), for a format the PC
// supports (0x18, 0x20 / 0x90 / 0xA0 RGBA, 0x41 / 0xC3 DXT1, 0xC5 DXT5).
size_t PcTextureBytes(uint8_t format, uint8_t mips, uint32_t w, uint32_t h);

// PC format 0xA0 (RGBA8, no stored mips: the PC builds them with gluBuild2DMipmaps).
Bytes EncodePcRgba(const Image& img);

// Box-filters `img` down to w x h (both powers of two, not larger than the image).
Image Downscale(const Image& img, uint32_t w, uint32_t h);
// Mean absolute difference per channel (0..255) of two images of equal size; alpha weighted.
double MeanAbsDiff(const Image& a, const Image& b);

// Minimal PNG writer (stored deflate, no compression) for the command-line tool.
Bytes EncodePng(const Image& img);
// PNG reader for the images the importer writes and ordinary 8-bit files: colour types 0 (grey),
// 2 (RGB), 4 (grey + alpha), 6 (RGBA), bit depth 8, not interlaced; any compression level (zlib
// inflate), all five row filters. Out: RGBA8, straight alpha. False for anything else or a
// damaged file (chunk CRCs are checked).
bool DecodePng(const uint8_t* data, size_t size, Image* out);

} } }
