// Raw DEFLATE (RFC 1951) decoder, used for PSP CSO images (each block is a raw deflate stream).
// Small and dependency-free; speed is not critical (an importer reads a few dozen MB once).
#pragma once

#include "content/Bytes.h"

namespace pmr { namespace enh { namespace content {

// Decodes a raw deflate stream (no zlib / gzip header). Appends to `out`. `maxOut` limits the
// output (0 = no limit). Returns false on a malformed stream. `consumed` (optional) gets the number
// of input bytes used.
bool InflateRaw(const uint8_t* in, size_t inLen, Bytes& out, size_t maxOut = 0, size_t* consumed = nullptr);

// zlib wrapper (2-byte header, Adler-32 trailer not checked).
bool InflateZlib(const uint8_t* in, size_t inLen, Bytes& out, size_t maxOut = 0);

} } }
