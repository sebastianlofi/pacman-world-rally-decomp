#ifndef PMR_PORT_H
#define PMR_PORT_H

#include <stddef.h>

#if defined(_MSC_VER)

#define PMR_MSVC 1
#if defined(_WIN64)
#define PMR_PTR64 1
typedef __int64 sptr;
typedef unsigned __int64 uptr;
#else
#define PMR_PTR64 0
typedef int sptr;
typedef unsigned int uptr;
#endif
typedef size_t usize;
typedef unsigned short wchar16;
#if defined(_WIN64)
#define __w64 long long
#endif
#define PMR_CDECL __cdecl
#define PMR_STDCALL __stdcall
#define PMR_FASTCALL __fastcall
#define PMR_FORCEINLINE __forceinline
#define PMR_NOINLINE __declspec(noinline)
#define PMR_ALIGN(n) __declspec(align(n))
#define PMR_NOVTABLE __declspec(novtable)
#define PMR_DLLIMPORT __declspec(dllimport)
#define PMR_NOTHROW __declspec(nothrow)
#define PMR_INT64 __int64

#else  // clang / gcc

#undef _FORTIFY_SOURCE
#define _FORTIFY_SOURCE 0
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define PMR_MSVC 0
#if defined(__LP64__) || defined(__x86_64__) || defined(__aarch64__) || defined(__arm64__)
#define PMR_PTR64 1
#else
#define PMR_PTR64 0
#endif

#if defined(__i386__)
#define PMR_CDECL __attribute__((cdecl))
#define PMR_STDCALL __attribute__((stdcall))
#define PMR_FASTCALL __attribute__((fastcall))
#define PMR_THISCALL __attribute__((thiscall))
#else
#define PMR_CDECL
#define PMR_STDCALL
#define PMR_FASTCALL
#define PMR_THISCALL
#endif
#define PMR_FORCEINLINE inline
#define PMR_NOINLINE __attribute__((noinline))
#define PMR_ALIGN(n) __attribute__((aligned(n)))
#define PMR_NOVTABLE
#define PMR_DLLIMPORT
#define PMR_NOTHROW __attribute__((nothrow))
#define PMR_INT64 long long

typedef intptr_t sptr;
typedef uintptr_t uptr;
typedef size_t usize;
typedef unsigned short wchar16;

#if PMR_PTR64
#define __w64 long long
#else
#define __w64
#endif

#define __cdecl PMR_CDECL
#define __stdcall PMR_STDCALL
#define __fastcall PMR_FASTCALL
#define __thiscall PMR_THISCALL
#define __forceinline PMR_FORCEINLINE
#define __int64 PMR_INT64
#define __declspec(x) PMR_DECLSPEC_##x
#define PMR_DECLSPEC_align(n) PMR_ALIGN(n)
#define PMR_DECLSPEC_noinline PMR_NOINLINE
#define PMR_DECLSPEC_nothrow PMR_NOTHROW
#define PMR_DECLSPEC_noreturn __attribute__((noreturn))
#define PMR_DECLSPEC_dllimport
#define PMR_DECLSPEC_novtable

#define _stricmp strcasecmp
#define stricmp strcasecmp
#define _strnicmp strncasecmp
#define strnicmp strncasecmp
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define strlcpy pmr_strlcpy

void* operator new[](size_t size, const char* file, int line);
void operator delete[](void* p, const char* file, int line);

inline usize pmr_wcslen16(const wchar16* s) { const wchar16* p = s; while (*p) p++; return (usize)(p - s); }

#endif

#define PMR_LAYOUT32 (!PMR_PTR64)
#if !PMR_MSVC || defined(__clang__)
#define PMR_STATIC_ASSERT(cond) static_assert(cond, #cond)
#define PMR_FILE_SIZE(type, size) static_assert(sizeof(type) == (size), "size of " #type)
#define PMR_FILE_OFFSET(type, member, off) \
    static_assert(__builtin_offsetof(type, member) == (off), "offset of " #type "::" #member)
#if PMR_LAYOUT32
#define PMR_SIZE(type, size) PMR_FILE_SIZE(type, size)
#define PMR_OFFSET(type, member, off) PMR_FILE_OFFSET(type, member, off)
#else
#define PMR_SIZE(type, size) static_assert(true, "")
#define PMR_OFFSET(type, member, off) static_assert(true, "")
#endif
#endif

#endif
