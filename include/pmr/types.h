#ifndef PMR_TYPES_H
#define PMR_TYPES_H

#if !defined(_MSC_VER) || defined(__clang__)
#include "pmr/port.h"
#endif

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned __int64   u64;
typedef signed char        s8;
typedef signed short       s16;
typedef signed int         s32;
typedef signed __int64     s64;
typedef float              f32;
typedef double             f64;
typedef int                BOOL32;

#ifndef NULL
#define NULL 0
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#define PMR_CAT2(a, b) a##b
#define PMR_CAT(a, b) PMR_CAT2(a, b)
#define PMR_STATIC_ASSERT(cond) typedef char PMR_CAT(pmr_static_assert_, __LINE__)[(cond) ? 1 : -1]
#define PMR_SIZE(type, size) PMR_STATIC_ASSERT(sizeof(type) == (size))
#define PMR_OFFSET(type, member, off) PMR_STATIC_ASSERT(((u32) & ((type*)0)->member) == (off))
#endif

#endif
