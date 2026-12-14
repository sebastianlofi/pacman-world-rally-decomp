// The OpenGL 1.x / NV_vertex_program enum values the game uses (and a few neighbours the emulation
// accepts). Values are from the OpenGL registry; names follow the GL headers without the type prefix
// collisions of <GL/gl.h>, so this header can be included next to the system GL headers.
#pragma once

#include <cstdint>

namespace pmr::gfx::gl {

using Enum = uint32_t;

// Primitives (glBegin, glDrawArrays, glDrawElements)
constexpr Enum POINTS = 0x0000, LINES = 0x0001, LINE_LOOP = 0x0002, LINE_STRIP = 0x0003,
               TRIANGLES = 0x0004, TRIANGLE_STRIP = 0x0005, TRIANGLE_FAN = 0x0006, QUADS = 0x0007,
               QUAD_STRIP = 0x0008, POLYGON = 0x0009;

// Comparison functions (depth, alpha, stencil)
constexpr Enum NEVER = 0x0200, LESS = 0x0201, EQUAL = 0x0202, LEQUAL = 0x0203, GREATER = 0x0204,
               NOTEQUAL = 0x0205, GEQUAL = 0x0206, ALWAYS = 0x0207;

// Blend factors
constexpr Enum ZERO = 0, ONE = 1, SRC_COLOR = 0x0300, ONE_MINUS_SRC_COLOR = 0x0301, SRC_ALPHA = 0x0302,
               ONE_MINUS_SRC_ALPHA = 0x0303, DST_ALPHA = 0x0304, ONE_MINUS_DST_ALPHA = 0x0305,
               DST_COLOR = 0x0306, ONE_MINUS_DST_COLOR = 0x0307, SRC_ALPHA_SATURATE = 0x0308;

// Faces, polygon modes, winding, shading
constexpr Enum FRONT = 0x0404, BACK = 0x0405, FRONT_AND_BACK = 0x0408;
constexpr Enum CW = 0x0900, CCW = 0x0901;
constexpr Enum POINT = 0x1B00, LINE = 0x1B01, FILL = 0x1B02;
constexpr Enum FLAT = 0x1D00, SMOOTH = 0x1D01;

// Capabilities (glEnable / glDisable)
constexpr Enum CULL_FACE = 0x0B44, LIGHTING = 0x0B50, COLOR_MATERIAL = 0x0B57, FOG = 0x0B60,
               DEPTH_TEST = 0x0B71, STENCIL_TEST = 0x0B90, NORMALIZE = 0x0BA1, ALPHA_TEST = 0x0BC0,
               DITHER = 0x0BD0, BLEND = 0x0BE2, SCISSOR_TEST = 0x0C11, TEXTURE_GEN_S = 0x0C60,
               TEXTURE_GEN_T = 0x0C61, TEXTURE_GEN_R = 0x0C62, TEXTURE_GEN_Q = 0x0C63, TEXTURE_2D = 0x0DE1,
               POLYGON_OFFSET_POINT = 0x2A01, POLYGON_OFFSET_LINE = 0x2A02, POLYGON_OFFSET_FILL = 0x8037,
               RESCALE_NORMAL = 0x803A, LIGHT0 = 0x4000, VERTEX_PROGRAM_NV = 0x8620,
               VERTEX_SHADER_EXT = 0x8780;

// Client arrays
constexpr Enum VERTEX_ARRAY = 0x8074, NORMAL_ARRAY = 0x8075, COLOR_ARRAY = 0x8076,
               TEXTURE_COORD_ARRAY = 0x8078, VERTEX_ATTRIB_ARRAY0_NV = 0x8650;

// Types
constexpr Enum BYTE = 0x1400, UNSIGNED_BYTE = 0x1401, SHORT = 0x1402, UNSIGNED_SHORT = 0x1403, INT = 0x1404,
               UNSIGNED_INT = 0x1405, FLOAT = 0x1406, DOUBLE = 0x140A;

// Matrices
constexpr Enum MODELVIEW = 0x1700, PROJECTION = 0x1701, TEXTURE = 0x1702;
constexpr Enum MODELVIEW_MATRIX = 0x0BA6, PROJECTION_MATRIX = 0x0BA7, TEXTURE_MATRIX = 0x0BA8;

// Lighting
constexpr Enum AMBIENT = 0x1200, DIFFUSE = 0x1201, SPECULAR = 0x1202, POSITION = 0x1203,
               SPOT_DIRECTION = 0x1204, SPOT_EXPONENT = 0x1205, SPOT_CUTOFF = 0x1206,
               CONSTANT_ATTENUATION = 0x1207, LINEAR_ATTENUATION = 0x1208, QUADRATIC_ATTENUATION = 0x1209,
               EMISSION = 0x1600, SHININESS = 0x1601, AMBIENT_AND_DIFFUSE = 0x1602,
               LIGHT_MODEL_LOCAL_VIEWER = 0x0B51, LIGHT_MODEL_TWO_SIDE = 0x0B52, LIGHT_MODEL_AMBIENT = 0x0B53;

// Fog
constexpr Enum FOG_DENSITY = 0x0B62, FOG_START = 0x0B63, FOG_END = 0x0B64, FOG_MODE = 0x0B65,
               FOG_COLOR = 0x0B66, EXP = 0x0800, EXP2 = 0x0801, LINEAR = 0x2601;

// Textures
constexpr Enum NEAREST = 0x2600, /* LINEAR = 0x2601 */ NEAREST_MIPMAP_NEAREST = 0x2700,
               LINEAR_MIPMAP_NEAREST = 0x2701, NEAREST_MIPMAP_LINEAR = 0x2702, LINEAR_MIPMAP_LINEAR = 0x2703;
constexpr Enum TEXTURE_MAG_FILTER = 0x2800, TEXTURE_MIN_FILTER = 0x2801, TEXTURE_WRAP_S = 0x2802,
               TEXTURE_WRAP_T = 0x2803, CLAMP = 0x2900, REPEAT = 0x2901, CLAMP_TO_EDGE = 0x812F;
constexpr Enum TEXTURE_ENV = 0x2300, TEXTURE_ENV_MODE = 0x2200, TEXTURE_ENV_COLOR = 0x2201,
               MODULATE = 0x2100, DECAL = 0x2101, REPLACE = 0x1E01 /* BLEND = 0x0BE2 */;
constexpr Enum ALPHA = 0x1906, RGB = 0x1907, RGBA = 0x1908, LUMINANCE = 0x1909, LUMINANCE_ALPHA = 0x190A;
constexpr Enum S = 0x2000, T = 0x2001, R = 0x2002, Q = 0x2003;
constexpr Enum TEXTURE_GEN_MODE = 0x2500, OBJECT_PLANE = 0x2501, EYE_PLANE = 0x2502,
               EYE_LINEAR = 0x2400, OBJECT_LINEAR = 0x2401, SPHERE_MAP = 0x2402;
constexpr Enum UNPACK_ALIGNMENT = 0x0CF5, PACK_ALIGNMENT = 0x0D05;

// Stencil
constexpr Enum KEEP = 0x1E00, REPLACE_OP = 0x1E01, INCR = 0x1E02, DECR = 0x1E03, INVERT = 0x150A;

// Clear bits
constexpr uint32_t DEPTH_BUFFER_BIT = 0x0100, STENCIL_BUFFER_BIT = 0x0400, COLOR_BUFFER_BIT = 0x4000;

// Attribute groups (glPushAttrib; the three clear bits above are groups too)
constexpr uint32_t CURRENT_BIT = 0x00001, POINT_BIT = 0x00002, LINE_BIT = 0x00004, POLYGON_BIT = 0x00008,
                   POLYGON_STIPPLE_BIT = 0x00010, PIXEL_MODE_BIT = 0x00020, LIGHTING_BIT = 0x00040, FOG_BIT = 0x00080,
                   ACCUM_BUFFER_BIT = 0x00200, VIEWPORT_BIT = 0x00800, TRANSFORM_BIT = 0x01000, ENABLE_BIT = 0x02000,
                   HINT_BIT = 0x08000, EVAL_BIT = 0x10000, LIST_BIT = 0x20000, TEXTURE_BIT = 0x40000,
                   SCISSOR_BIT = 0x80000, ALL_ATTRIB_BITS = 0x000FFFFF;
constexpr Enum MATRIX_MODE = 0x0BA0, VIEWPORT = 0x0BA2, ATTRIB_STACK_DEPTH = 0x0BB0, MAX_ATTRIB_STACK_DEPTH = 0x0D35,
               TEXTURE_BINDING_2D = 0x8069;

// Hints, strings, queries
constexpr Enum PERSPECTIVE_CORRECTION_HINT = 0x0C50, NICEST = 0x1102, DONT_CARE = 0x1100;
constexpr Enum VENDOR = 0x1F00, RENDERER = 0x1F01, VERSION = 0x1F02, EXTENSIONS = 0x1F03;
constexpr Enum MAX_TEXTURE_SIZE = 0x0D33, MAX_TEXTURE_UNITS_ARB = 0x84E2,
               MAX_TEXTURE_MAX_ANISOTROPY_EXT = 0x84FF;

// NV_vertex_program
constexpr Enum MODELVIEW_PROJECTION_NV = 0x8629, IDENTITY_NV = 0x862A, INVERSE_NV = 0x862B,
               TRANSPOSE_NV = 0x862C, INVERSE_TRANSPOSE_NV = 0x862D;

// Errors
constexpr Enum NO_ERROR = 0, INVALID_ENUM = 0x0500, INVALID_VALUE = 0x0501, INVALID_OPERATION = 0x0502,
               STACK_OVERFLOW = 0x0503, STACK_UNDERFLOW = 0x0504;

}  // namespace pmr::gfx::gl
