/* The single-file PMR.exe (packaging/windows/build_x86.sh --embed-dll): pmr_enh.dll (SDL3 and the MinGW runtime
 * linked in statically) is not a file next to the exe but a block of the exe's read-only data
 * (packaging/windows/embed_dll.py writes it, with one pointer per export of the DLL in place of the import library's
 * __imp__ slots and the thunks that jump through them). Before the game's first global constructor (.CRT$XCB, the
 * game's own run in .CRT$XCU) this loader maps the block as the Windows loader would map the DLL: sections, base
 * relocations, imports (Windows' own DLLs only), page protections, the DLL's TLS callbacks and its entry point; then
 * it fills every pointer from the DLL's export table. Thread start / end and process end reach the DLL through the
 * exe's own TLS callback (.CRT$XLB), as the loader's notifications reach a DLL. The DLL uses no implicit TLS
 * (__declspec(thread) / native __thread: no %fs:0x2c access; embed_dll.py checks), so no TLS slot is needed.
 * Compiled with clang-cl like port/win32/HookBridge.cpp; no headers (MSVC 7.1 brings no windows.h). */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define WINAPI __stdcall

__declspec(dllimport) void* WINAPI VirtualAlloc(void* addr, unsigned long size, u32 type, u32 protect);
__declspec(dllimport) int WINAPI VirtualProtect(void* addr, unsigned long size, u32 protect, u32* old);
__declspec(dllimport) void* WINAPI LoadLibraryA(const char* name);
__declspec(dllimport) void* WINAPI GetProcAddress(void* module, const char* name);
__declspec(dllimport) int WINAPI FlushInstructionCache(void* process, const void* addr, unsigned long size);
__declspec(dllimport) void* WINAPI GetCurrentProcess(void);
__declspec(dllimport) void WINAPI ExitProcess(u32 code);
__declspec(dllimport) int WINAPI MessageBoxA(void* owner, const char* text, const char* caption, u32 type);

/* embed_dll.py: the DLL's bytes, and { export name, slot } pairs ended by { 0, 0 } */
extern const u8 pmr_enh_embedded_dll[];
extern const u8 pmr_enh_embedded_dll_end[];
struct EmbeddedImport { const char* name; void** slot; };
extern const struct EmbeddedImport pmr_enh_embedded_imports[];

typedef int (WINAPI *DllEntry)(void* inst, u32 reason, void* reserved);
typedef void (WINAPI *TlsCallback)(void* inst, u32 reason, void* reserved);

static u8* g_base;
static DllEntry g_entry;
static TlsCallback* g_tls;

#define RD16(p) (*(const u16*)(p))
#define RD32(p) (*(const u32*)(p))

static void Fail(const char* what, const char* detail)
{
    char msg[512];
    int n = 0;
    const char* parts[3] = { "The program's enhancement library could not be loaded: ", what, detail };
    int i;
    for (i = 0; i < 3; i++) {
        const char* s = parts[i];
        while (s && *s && n < (int)sizeof(msg) - 1)
            msg[n++] = *s++;
    }
    msg[n] = 0;
    MessageBoxA(0, msg, "Pac-Man World Rally", 0x10 /* MB_ICONERROR */);
    ExitProcess(1);
}

static int Same(const char* a, const char* b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void* Export(const u8* base, const u8* nt, const char* name)
{
    const u8* dd = nt + 24 + 96;
    u32 rva = RD32(dd + 0), size = RD32(dd + 4), i;
    const u8* ed;
    if (!rva)
        return 0;
    ed = base + rva;
    for (i = 0; i < RD32(ed + 24); i++) {
        if (Same((const char*)base + RD32(base + RD32(ed + 32) + 4 * i), name)) {
            u16 ord = RD16(base + RD32(ed + 36) + 2 * i);
            u32 f = RD32(base + RD32(ed + 28) + 4 * ord);
            if (f >= rva && f < rva + size)
                return 0;   /* a forwarder: never made by the DLL's link */
            return (void*)(base + f);
        }
    }
    return 0;
}

static void Load(void)
{
    const u8* img = pmr_enh_embedded_dll;
    const u8 *nt, *opt, *sec, *dd;
    u32 nsec, imageBase, sizeImage, i;
    u8* base;
    const struct EmbeddedImport* imp;

    if (img[0] != 'M' || img[1] != 'Z')
        Fail("no DLL image", "");
    nt = img + RD32(img + 0x3C);
    opt = nt + 24;
    if (RD32(nt) != 0x4550 || RD16(nt + 4) != 0x14C || RD16(opt) != 0x10B)
        Fail("not a 32-bit x86 DLL", "");
    nsec = RD16(nt + 6);
    sec = opt + RD16(nt + 20);
    imageBase = RD32(opt + 28);
    sizeImage = RD32(opt + 56);

    base = (u8*)VirtualAlloc((void*)imageBase, sizeImage, 0x3000 /* MEM_RESERVE | MEM_COMMIT */, 0x04 /* RW */);
    if (!base)
        base = (u8*)VirtualAlloc(0, sizeImage, 0x3000, 0x04);
    if (!base)
        Fail("out of memory", "");
    for (i = 0; i < RD32(opt + 60); i++)   /* SizeOfHeaders */
        base[i] = img[i];
    for (i = 0; i < nsec; i++) {
        const u8* s = sec + 40 * i;
        u32 va = RD32(s + 12), raw = RD32(s + 16), ptr = RD32(s + 20), j;
        if (va + raw > sizeImage)
            raw = sizeImage - va;
        for (j = 0; j < raw; j++)
            base[va + j] = img[ptr + j];
    }
    nt = base + RD32(base + 0x3C);
    opt = nt + 24;
    dd = opt + 96;

    /* base relocations (IMAGE_REL_BASED_HIGHLOW) */
    if ((u32)base != imageBase) {
        u32 rva = RD32(dd + 5 * 8), size = RD32(dd + 5 * 8 + 4), off = 0;
        u32 delta = (u32)base - imageBase;
        if (!rva)
            Fail("the DLL has no relocations", "");
        while (off + 8 <= size) {
            const u8* blk = base + rva + off;
            u32 page = RD32(blk), bsize = RD32(blk + 4), k;
            if (bsize < 8)
                break;
            for (k = 0; k < (bsize - 8) / 2; k++) {
                u16 e = RD16(blk + 8 + 2 * k);
                if ((e >> 12) == 3)
                    *(u32*)(base + page + (e & 0xFFF)) += delta;
                else if ((e >> 12) != 0)
                    Fail("unknown relocation type", "");
            }
            off += bsize;
        }
        *(u32*)(opt + 28) = (u32)base;
    }

    /* imports */
    if (RD32(dd + 8)) {
        const u8* d;
        for (d = base + RD32(dd + 8); RD32(d + 12); d += 20) {
            const char* dll = (const char*)base + RD32(d + 12);
            void* h = LoadLibraryA(dll);
            u32* ft = (u32*)(base + RD32(d + 16));
            const u32* names = RD32(d) ? (const u32*)(base + RD32(d)) : ft;
            if (!h)
                Fail("missing system DLL ", dll);
            for (; *names; names++, ft++) {
                void* f = (*names & 0x80000000u) ? GetProcAddress(h, (const char*)(*names & 0xFFFF))
                                                 : GetProcAddress(h, (const char*)base + *names + 2);
                if (!f)
                    Fail("missing function in ", dll);
                *ft = (u32)f;
            }
        }
    }

    /* page protections of the sections, the headers read-only */
    {
        u32 old, align = RD32(opt + 32);
        VirtualProtect(base, RD32(opt + 60), 0x02, &old);
        for (i = 0; i < nsec; i++) {
            const u8* s = sec + 40 * i;   /* the original headers: same table */
            u32 c = RD32(s + 36), size = RD32(s + 8), prot;
            int x = (c & 0x20000000u) != 0, r = (c & 0x40000000u) != 0, w = (c & 0x80000000u) != 0;
            if (!size)
                size = RD32(s + 16);
            size = (size + align - 1) / align * align;
            if (!size)
                continue;
            prot = x ? (w ? 0x40 : (r ? 0x20 : 0x10)) : (w ? 0x04 : 0x02);
            VirtualProtect(base + RD32(s + 12), size, prot, &old);
        }
    }
    FlushInstructionCache(GetCurrentProcess(), base, sizeImage);

    g_base = base;
    if (RD32(dd + 9 * 8)) {   /* TLS: callbacks only (no TLS data is used, see the header) */
        const u8* tls = base + RD32(dd + 9 * 8);
        g_tls = (TlsCallback*)RD32(tls + 12);
        if (g_tls) {
            TlsCallback* cb;
            for (cb = g_tls; *cb; cb++)
                (*cb)(base, 1 /* DLL_PROCESS_ATTACH */, 0);
        }
    }
    if (RD32(opt + 16)) {
        g_entry = (DllEntry)(base + RD32(opt + 16));
        if (!g_entry(base, 1 /* DLL_PROCESS_ATTACH */, 0))
            Fail("its start-up failed", "");
    }

    for (imp = pmr_enh_embedded_imports; imp->name; imp++) {
        void* f = Export(base, nt, imp->name);
        if (!f)
            Fail("no export ", imp->name);
        *imp->slot = f;
    }
}

/* the thread and process notifications the Windows loader would send the DLL */
static void WINAPI ExeTlsCallback(void* inst, u32 reason, void* reserved)
{
    (void)inst;
    (void)reserved;
    if (!g_base || reason == 1)
        return;
    if (reason == 0 && g_entry)   /* DLL_PROCESS_DETACH: the entry first, as the loader does */
        g_entry(g_base, reason, 0);
    if (g_tls) {
        TlsCallback* cb;
        for (cb = g_tls; *cb; cb++)
            (*cb)(g_base, reason, 0);
    }
    if (reason != 0 && g_entry)   /* DLL_THREAD_ATTACH / DLL_THREAD_DETACH */
        g_entry(g_base, reason, 0);
}

typedef void (__cdecl *Initializer)(void);
static void __cdecl LoadEmbeddedDll(void) { Load(); }

#pragma section(".CRT$XCB", read)
__declspec(allocate(".CRT$XCB")) __attribute__((used)) const Initializer pmr_enh_embedded_init = LoadEmbeddedDll;

/* the exe's TLS directory (libcmt's tlssup: _tls_used, the callback list .CRT$XLA .. .CRT$XLZ) */
extern const u32 _tls_used;
__attribute__((used)) const u32* const pmr_enh_tls_used_ref = &_tls_used;
#pragma section(".CRT$XLB", read)
__declspec(allocate(".CRT$XLB")) __attribute__((used)) const TlsCallback pmr_enh_embedded_tls = ExeTlsCallback;
