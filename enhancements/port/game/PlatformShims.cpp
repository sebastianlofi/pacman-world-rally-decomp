// The Windows API calls the game units still make in the native game build (pmr_game),
// after the hook patches: the subset port/game_link_report.py lists as class "platform". Each one does what the
// game needs from it on macOS / Linux, through the enhancement layers where one exists (hooks::TicksNs, SaveRoot,
// SleepNs through the SDL3 runtime), else with the C++ / POSIX library.
//
// The decomp declares these extern "C" with Win32 types; on x86_64 / arm64 __stdcall is nothing, so the plain C
// names below link with those declarations. Handles are opaque pointers.
//
// What the calls are for (callers):
//   memory manager mutex (unit_00470000 / b6_memory)     CreateMutexA, WaitForSingleObject, ReleaseMutex
//   the streaming thread (unit_00470000)                 _beginthread, _endthread
//   timer, sleep (unit_00470000, GLExtensions)           timeGetTime, Sleep
//   save / settings folders (gs_0046B000, unit_00470000, GameSettings_Process_Game_)
//                                                        SHGetSpecialFolderPathA, GetFileAttributesA,
//                                                        CreateDirectoryA, GetDiskFreeSpaceExA
//   clock (unit_0047B000 0x0047C710)                     GetSystemTime
//   the GL caps probe's dummy window (GLCaps4B8200::Probe, GLExtensions.cpp) and the original window code that the
//   SDL3 window (hooks/02) no longer reaches (unit_0047B000, w5_WndProc, Display_GL):
//                                                        GetDC, ReleaseDC, GetDesktopWindow, GetDeviceCaps,
//                                                        CreateWindowExA, DestroyWindow, ChoosePixelFormat,
//                                                        SetPixelFormat, PeekMessageA, RegisterClassExA, LoadIconA,
//                                                        LoadCursorA, GetStockObject, GetModuleHandleA,
//                                                        DefWindowProcA, ShowWindow, IsIconic, GetActiveWindow,
//                                                        ClientToScreen, PostQuitMessage, ShowCursor,
//                                                        ChangeDisplaySettingsA, MessageBoxA, CoUninitialize
//   DirectInput (unit_00478400, w5_InputManager, gs_0046B000): DirectInput8Create gives an IDirectInput8 without
//   devices (InputManagerPC::Create_ needs one); keyboard and pads come from SDL3 through hooks/06. The GUIDs and data formats are only
//   compared / passed to a device.
//   Winsock (sbinet): WSAStartup / WSACleanup succeed; the network itself is net/RtimeStub ("no network").
#include <sys/stat.h>
#ifndef _WIN32
#include <sys/statvfs.h>
#include <pthread.h>
#include <unistd.h>


#endif
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <new>
#include <string>

#include "game/HookApi.h"

namespace {

namespace hooks = pmr::enh::hooks;

void Note(const char* what)
{
    if (std::getenv("PMR_GAME_TRACE"))
        std::fprintf(stderr, "pmr_game: Win32 shim %s\n", what);
}

// A game path ("C:\...\Pac-Man World Rally\Save") as a native one: separators, and the case-insensitive lookup
// of hooks::ResolveFilePath (common/Paths).
std::string NativePath(const char* path, bool forWrite)
{
    char buf[1024];
    const char* r = hooks::ResolveFilePath(path, forWrite, buf, sizeof(buf));
    std::string s = r ? r : path;
    for (char& c : s)
        if (c == '\\')
            c = '/';
    return s;
}

int g_fakeObject[16];   // distinct non-null handles for the fake window / DC / class objects
int g_cursorCount = 0;

#ifndef _WIN32
struct ThreadStart
{
    void (*start)(void*);
    void* arg;
};

void* ThreadMain(void* p)
{
    ThreadStart s = *static_cast<ThreadStart*>(p);
    std::free(p);
    s.start(s.arg);
    return nullptr;
}


#endif
}  // namespace

extern "C" {

#ifndef _WIN32
// ---- memory manager mutex
// No operator new here or in the thread start: the game replaces the global operator new with its own heap
// (sbi::Memory::Allocate, unit_00470000), whose first call creates this mutex.
void* CreateMutexA(void*, int owner, const char*)
{
    void* mem = std::malloc(sizeof(std::recursive_mutex));
    if (!mem)
        return nullptr;
    std::recursive_mutex* m = ::new (mem) std::recursive_mutex;
    if (owner)
        m->lock();
    return m;
}
unsigned WaitForSingleObject(void* h, unsigned)
{
    if (!h)
        return 0xFFFFFFFFu;   // WAIT_FAILED
    static_cast<std::recursive_mutex*>(h)->lock();
    return 0;                 // WAIT_OBJECT_0
}
int ReleaseMutex(void* h)
{
    if (!h)
        return 0;
    static_cast<std::recursive_mutex*>(h)->unlock();
    return 1;
}

// ---- threads (libcmt's _beginthread / _endthread)
unsigned long _beginthread(void (*start)(void*), unsigned stackSize, void* arg)
{
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (stackSize)
        pthread_attr_setstacksize(&attr, stackSize < 0x10000 ? 0x10000 : stackSize);
    pthread_t t;
    ThreadStart* s = static_cast<ThreadStart*>(std::malloc(sizeof(ThreadStart)));
    if (!s) {
        pthread_attr_destroy(&attr);
        return static_cast<unsigned long>(-1);
    }
    s->start = start;
    s->arg = arg;
    int rc = pthread_create(&t, &attr, ThreadMain, s);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        std::free(s);
        return static_cast<unsigned long>(-1);
    }
    return static_cast<unsigned long>(reinterpret_cast<uintptr_t>(t) | 1);
}
void _endthread(void)
{
    pthread_exit(nullptr);
}

// ---- time
unsigned timeGetTime()
{
    return static_cast<unsigned>(hooks::TicksNs() / 1000000u);
}
void Sleep(unsigned ms)
{
    usleep(static_cast<useconds_t>(ms) * 1000u);
}
struct SystemTimeWin32 { uint16_t year, month, dayOfWeek, day, hour, minute, second, ms; };
void GetSystemTime(SystemTimeWin32* t)
{
    // Win32 semantics (UTC, one SYSTEMTIME). Note: gs_range1.cpp's SaveFrameBuffer declares an extern "C"
    // GetSystemTime with seven pointers, meaning the game's own wrapper 0x0047C710 (unit_0047B000); natively both
    // are the C name GetSystemTime, and this Win32 one wins. Decomp fix: declare the wrapper by its real name.
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    std::tm tm;
    gmtime_r(&ts.tv_sec, &tm);
    t->year = static_cast<uint16_t>(tm.tm_year + 1900);
    t->month = static_cast<uint16_t>(tm.tm_mon + 1);
    t->dayOfWeek = static_cast<uint16_t>(tm.tm_wday);
    t->day = static_cast<uint16_t>(tm.tm_mday);
    t->hour = static_cast<uint16_t>(tm.tm_hour);
    t->minute = static_cast<uint16_t>(tm.tm_min);
    t->second = static_cast<uint16_t>(tm.tm_sec);
    t->ms = static_cast<uint16_t>(ts.tv_nsec / 1000000);
}


#endif
// ---- folders
int SHGetSpecialFolderPathA(void*, char* path, int csidl, int)
{
    // CSIDL_PERSONAL (5, "My Documents"): the save root the SDL3 runtime chose (hooks::SaveRoot: the user data
    // folder's parent, common/Paths.h SaveLayout); the game appends "\Pac-Man World Rally\...".
    const char* root = hooks::SaveRoot();
    std::string r = root && *root ? root : (std::getenv("HOME") ? std::getenv("HOME") : ".");
    while (!r.empty() && (r.back() == '/' || r.back() == '\\'))
        r.pop_back();
    if (csidl != 5)
        Note("SHGetSpecialFolderPathA: CSIDL other than 5");
    std::snprintf(path, 260, "%s", r.c_str());
    return 1;
}
#ifndef _WIN32
unsigned GetFileAttributesA(const char* path)
{
    struct stat st;
    if (!path || stat(NativePath(path, false).c_str(), &st) != 0)
        return 0xFFFFFFFFu;               // INVALID_FILE_ATTRIBUTES
    return S_ISDIR(st.st_mode) ? 0x10u : 0x80u;   // FILE_ATTRIBUTE_DIRECTORY / NORMAL
}
int CreateDirectoryA(const char* path, void*)
{
    if (!path)
        return 0;
    return mkdir(NativePath(path, true).c_str(), 0755) == 0 ? 1 : 0;
}
int GetDiskFreeSpaceExA(const char* dir, uint64_t* avail, uint64_t* total, uint64_t* totalFree)
{
    struct statvfs s;
    std::string p = dir && *dir ? NativePath(dir, true) : std::string(".");
    if (statvfs(p.c_str(), &s) != 0 && statvfs(".", &s) != 0)
        return 0;
    if (avail)
        *avail = static_cast<uint64_t>(s.f_bavail) * s.f_frsize;
    if (total)
        *total = static_cast<uint64_t>(s.f_blocks) * s.f_frsize;
    if (totalFree)
        *totalFree = static_cast<uint64_t>(s.f_bfree) * s.f_frsize;
    return 1;
}


#endif
// ---- window / GDI / WGL set-up that the SDL3 window replaces
void* GetDesktopWindow() { return &g_fakeObject[0]; }
void* GetActiveWindow() { return &g_fakeObject[0]; }
void* GetDC(void*) { return &g_fakeObject[1]; }
int ReleaseDC(void*, void*) { return 1; }
int GetDeviceCaps(void*, int index)
{
    switch (index) {
    case 12: return 32;    // BITSPIXEL
    case 14: return 1;     // PLANES
    case 116: return 60;   // VREFRESH
    default: return 0;
    }
}
void* CreateWindowExA(unsigned, const char*, const char* name, unsigned, int, int, int, int, void*, void*, void*,
                      void*)
{
    Note(name ? name : "CreateWindowExA");
    return &g_fakeObject[2];
}
int DestroyWindow(void*) { return 1; }
int ChoosePixelFormat(void*, const void*) { return 1; }
int SetPixelFormat(void*, int, const void*) { return 1; }
int PeekMessageA(void*, void*, unsigned, unsigned, unsigned) { return 0; }
unsigned short RegisterClassExA(const void*) { return 1; }
void* LoadIconA(void*, const char*) { return &g_fakeObject[3]; }
void* LoadCursorA(void*, const char*) { return &g_fakeObject[4]; }
void* GetStockObject(int) { return &g_fakeObject[5]; }
void* GetModuleHandleA(const char*) { return &g_fakeObject[6]; }
long DefWindowProcA(void*, unsigned, unsigned, long) { return 0; }
int ShowWindow(void*, int) { return 1; }
int IsIconic(void*) { return 0; }
int ClientToScreen(void*, void*) { return 1; }
void PostQuitMessage(int) { Note("PostQuitMessage"); }
int ShowCursor(int show)
{
    g_cursorCount += show ? 1 : -1;
    return g_cursorCount;
}
long ChangeDisplaySettingsA(void*, unsigned) { return 0; }   // DISP_CHANGE_SUCCESSFUL: the window mode is SDL3's
int MessageBoxA(void*, const char* text, const char* caption, unsigned)
{
    std::fprintf(stderr, "pmr_game: message box \"%s\": %s\n", caption ? caption : "", text ? text : "");
    return 1;   // IDOK
}
long CoUninitialize() { return 0; }

// ---- DirectInput: an IDirectInput8A with no devices (input is SDL3's, hooks/06). The game must get one:
// IO::InputManagerPC::Create_ (0x00476660) fails the whole start-up when DirectInput8Create fails, and the keyboard
// enumeration (0x004775B0 / 0x004787B0) has to succeed. Enumerations call no callback; CreateDevice fails. Slots in
// IDirectInput8A order (no destructor, so Itanium and COM slots agree).
struct FakeDirectInput8 {
    virtual long QueryInterface(const void*, void** out) { if (out) *out = nullptr; return kNoInterface; }
    virtual unsigned AddRef() { return 1; }
    virtual unsigned Release() { return 1; }
    virtual long CreateDevice(const void*, void** out, void*) { if (out) *out = nullptr; return kFail; }
    virtual long EnumDevices(unsigned, void*, void*, unsigned) { return 0; }
    virtual long GetDeviceStatus(const void*) { return kFail; }
    virtual long RunControlPanel(void*, unsigned) { return kFail; }
    virtual long Initialize(void*, unsigned) { return 0; }
    virtual long FindDevice(const void*, const char*, void*) { return kFail; }
    virtual long EnumDevicesBySemantics(const char*, void*, void*, void*, unsigned) { return 0; }
    virtual long ConfigureDevices(void*, void*, unsigned, void*) { return kFail; }
    static constexpr long kFail = static_cast<long>(static_cast<int>(0x80004005u));          // E_FAIL
    static constexpr long kNoInterface = static_cast<long>(static_cast<int>(0x80004002u));   // E_NOINTERFACE
};

long DirectInput8Create(void*, unsigned, const void*, void** out, void*)
{
    static FakeDirectInput8 di;
    if (out)
        *out = &di;
    Note("DirectInput8Create (no DirectInput devices)");
    return 0;   // DI_OK
}
#ifndef _WIN32  // SDL3 supplies the DirectInput GUIDs on Windows.
struct GuidWin32 { uint32_t a; uint16_t b, c; uint8_t d[8]; };
#define PMR_DI_EFFECT(name, n) \
    extern const GuidWin32 name = {0x13541C20u + (n), 0x8E33, 0x11D0, {0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35}};
PMR_DI_EFFECT(GUID_ConstantForce, 0)
PMR_DI_EFFECT(GUID_Square, 2)
PMR_DI_EFFECT(GUID_Sine, 3)
PMR_DI_EFFECT(GUID_Triangle, 4)
PMR_DI_EFFECT(GUID_SawtoothUp, 5)
PMR_DI_EFFECT(GUID_SawtoothDown, 6)
PMR_DI_EFFECT(GUID_Spring, 7)
PMR_DI_EFFECT(GUID_Damper, 8)
#undef PMR_DI_EFFECT
extern const GuidWin32 GUID_XAxis = {0xA36D02E0u, 0xC9F3, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};
extern const GuidWin32 IID_IDirectInput8A = {0xBF798030u, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}};
#endif
// DIDATAFORMAT records: only handed to a device's SetDataFormat, and there is no device.
extern const unsigned char c_dfDIJoystick[64] = {};
extern const unsigned char c_dfDIKeyboard[64] = {};
extern const unsigned char c_dfDIMouse2[64] = {};

// ---- Winsock (the network layer itself is net/RtimeStub)
#ifndef _WIN32
int WSAStartup(unsigned short, void*)
{
    return 0;   // the WSADATA is not read back
}
int WSACleanup() { return 0; }
#endif


}  // extern "C"
