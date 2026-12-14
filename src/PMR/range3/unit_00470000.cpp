#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Plane.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/TimeHandler.h"
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/InputDevice.h"
#include "pmr/InputSet.h"
#include "pmr/InputDeviceDI.h"

extern "C" __declspec(dllimport) long __stdcall CoUninitialize();
extern "C" __declspec(dllimport) int __stdcall ShowCursor(int show);

// FUNCTION: PMR 0x00474DE0
float Identity_474DE0(float x)
{
    return x;
}

u32 g_deviceLastError;

// FUNCTION: PMR 0x00474FB0 // PSP: FileManager_GetDeviceLastError(unsigned int)
u32 FileManager_GetDeviceLastError()
{
    return g_deviceLastError;
}

// FUNCTION: PMR 0x00474FF0
bool Reset_474FF0()
{
    g_deviceLastError = 0;
    return false;
}

// FUNCTION: PMR 0x00474D50
bool IsType9_474D50(int type)
{
    bool r = false;
    if (type == 9)
        r = true;
    return r;
}

// FUNCTION: PMR 0x00474D60
bool IsType8_474D60(int type)
{
    bool r = false;
    if (type == 8)
        r = true;
    return r;
}

// FUNCTION: PMR 0x00474D70
bool IsType13_474D70(int type)
{
    bool r = false;
    if (type == 13)
        r = true;
    return r;
}

extern float g_fTimeMult;
extern u16 g_iFrameRateLock;

// FUNCTION: PMR 0x0047C700
void Shutdown_47C700()
{
    CoUninitialize();
    ShowCursor(1);
}

class C47E000
{
public:
    u16 m_0;
    u16 m_2;
    void Clear();
};

// FUNCTION: PMR 0x0047E000
void C47E000::Clear()
{
    m_2 = 0;
    m_0 = 0;
}

namespace IO { class InputManager : public Singleton<InputManager>
{
public:
    virtual ~InputManager() {}
    virtual bool Create_() = 0;
    virtual void Heartbeat();
    u32 m_count;
    int m_size;
    InputSet* m_items;
#if defined(_MSC_VER)
    u32 m_10;
    u32 m_14;
}; }
#else
    void* m_10;
    void* m_14;
}; }
#endif

// FUNCTION: PMR 0x00476520 // PSP: IO::InputDevice::SetAxisTable(const unsigned short*, unsigned short)
void IO::InputDevice::SetAxisTable(const u16* table, u16 count)
{
    m_axisTable = table;
    m_axisCount = count;
}

struct _ProfileInfo
{
    u32 data[0x53];
};
extern _ProfileInfo g_ProfileInfo;

// FUNCTION: PMR 0x00476300 // PSP: FileManager_SetProfileInfo(_ProfileInfo*)
void FileManager_SetProfileInfo(const _ProfileInfo* src)
{
    g_ProfileInfo = *src;
}

extern "C" unsigned long __cdecl _beginthread(void(__cdecl* start)(void*), unsigned stackSize, void* arg);

// FUNCTION: PMR 0x0047C7C0
unsigned long StartThread_47C7C0(void(__cdecl* start)(void*), void* arg, unsigned unused)
{
    return _beginthread(start, 0, arg);
}

extern "C" void __cdecl _endthread(void);

// FUNCTION: PMR 0x0047C7E0 // PSP: EndThread()
void EndThread()
{
    _endthread();
}

__declspec(noinline) void SinCosRad(float angle, float* s, float* c);

__declspec(noinline) void SinCos(float degrees, float* s, float* c);

// FUNCTION: PMR 0x004765D0 // PSP: IO::InputDevice::InputDevice()
IO::InputDevice::InputDevice()
{
    m_4 = 0xFFFFFFFF;
    m_axisTable = 0;
    m_axisCount = 0;
}

struct IUnk478AA0
{
    virtual long __stdcall M0() = 0;
    virtual long __stdcall M1() = 0;
    virtual long __stdcall M2() = 0;
    virtual long __stdcall M3() = 0;
    virtual long __stdcall M4() = 0;
    virtual long __stdcall M5() = 0;
    virtual long __stdcall M6() = 0;
    virtual long __stdcall M7() = 0;
    virtual long __stdcall M8() = 0;
    virtual long __stdcall M9(u32* out) = 0;
    virtual long __stdcall M10() = 0;
    virtual long __stdcall M11() = 0;
};

// FUNCTION: PMR 0x00478AA0
long Call8IfOk_478AA0(IUnk478AA0* target, IUnk478AA0* check)
{
    long r = check->M7();
    if (r >= 0)
        r = target->M8();
    return r;
}

// FUNCTION: PMR 0x00478AE0
bool IsStateOne_478AE0(IUnk478AA0* obj)
{
    u32 state = 0;
    if (obj->M9(&state) >= 0)
        return state == 1;
    return false;
}

// FUNCTION: PMR 0x00478AC0
long Call11IfOk_478AC0(IUnk478AA0* target, IUnk478AA0* check)
{
    long r = check->M7();
    if (r >= 0)
        r = target->M11();
    return r;
}

class C47C1D0
{
public:
    u8 pad0[0x1C];
    bool m_valid;
    void Func_47C1D0(const char* text);
};
C47C1D0 g_80DB40;

__declspec(noinline) void Set_47C560(const char* const* p);

// FUNCTION: PMR 0x0047C560
void Set_47C560(const char* const* p)
{
    g_80DB40.Func_47C1D0(*p);
    g_80DB40.m_valid = true;
}

// FUNCTION: PMR 0x00474D20 // PSP: World_SetFog_(Color)
void World_SetFog_(Color a)
{
    Singleton<Gfx::GFX_Base>::pSingleton->SetFog(Gfx::FOG_0, 0.0f, 1.0f, a);
}

struct PCFile
{
    FILE* m_file;
    char m_name[0x100];
};
PCFile g_pcFiles[4];

__declspec(noinline) long Tell_4755B0(char index);

// FUNCTION: PMR 0x004755B0
long Tell_4755B0(char index)
{
    return ftell(g_pcFiles[index].m_file);
}

extern u32 g_fileManagerDefaultDevice;

// FUNCTION: PMR 0x00474FC0
bool IsModeOk_474FC0(u32 mode)
{
    if (!mode)
        mode = g_fileManagerDefaultDevice;
    if (mode > 0 && (mode <= 2 || mode == 11))
        return true;
    return false;
}

class C477130
{
public:
    u8 data[0x2568];
    void Func_477130(u32 a, u32 b);
};

namespace IO {
class __declspec(novtable) InputManagerPC : public InputManager
{
public:
    InputSet m_pads[4];
#if defined(_MSC_VER)
    u8 pad95B8[0x95C0 - 0x95B8];
#else
    void* pad95B8[2];
#endif
    KeyboardDI m_95C0;
    C4785E0 m_96D0;
    virtual ~InputManagerPC();
    virtual bool Create_();
    virtual void Heartbeat();
    u32 GetDeviceValue(int pad, int slot);
    const char* GetDeviceName(int pad, int slot);
};
}

// FUNCTION: PMR 0x00476910
IO::InputManagerPC::~InputManagerPC()
{
}

// FUNCTION: PMR 0x00476630 // PSP: IO::InputManagerPSP::Heartbeat() (the PC override)
void IO::InputManagerPC::Heartbeat()
{
    m_95C0.Poll();
    m_96D0.UpdateActive();
    InputManager::Heartbeat();
}

struct Slot80D620
{
    s8 m_0;
    u8 pad1[0x1B];
};

struct FileInfo
{
    int m_0;
    u8 pad4[8];
    int m_size;
    u8 pad10[4];
    int m_pos;
    s8 m_18;
    u8 pad19[3];
};
FileInfo g_files[4];
void Func_475B70(int code);

// FUNCTION: PMR 0x00476290
void ForEachUsedSlot_476290()
{
    u32 i = 0;
    FileInfo* d = g_files;
    for (int n = 4; n != 0; n--)
    {
        if (d->m_18 != -1)
            Func_475B70(((d->m_0 << 8) | d->m_18) << 8 | i);
        i++;
        d++;
    }
}

// FUNCTION: PMR 0x00476360
int FindFreeSlot_476360()
{
    int i = 0;
    for (u32 off = 0; off < 4; off++, i++)
        if (g_files[off].m_18 == -1)
            break;
    if (i == 4)
        i = -1;
    return i;
}

void Free_479400(void* p);

class C474AC0
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x1C, 0x20)];
    u32 m_1C;
    void* m_20;
    void Release();
};

// FUNCTION: PMR 0x00474AC0
void C474AC0::Release()
{
    if (m_20)
    {
        Free_479400(m_20);
        m_20 = 0;
    }
    m_1C = 0;
}

struct Pair474B40
{
    u32 m_0;
    __w64 unsigned int m_4;
    __w64 unsigned int m_8;
};

class C474B40
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x20, 0x28)];   // (DynamicObjectManager_Process::m_slots)
    Pair474B40* m_20;
    void ClearEntry(int i);
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C474AC0, m_20) == 0x28 && __builtin_offsetof(C474B40, m_20) == 0x28),
              "DynamicObjectManager_Process::m_slots natively");
static_assert(sizeof(Pair474B40) == 3 * sizeof(void*), "Pair474B40: DOMEntryData (mask, thing, velocity)");
#endif

// FUNCTION: PMR 0x00474B40
void C474B40::ClearEntry(int i)
{
    m_20[i].m_0 = 0;
    m_20[i].m_4 = 0;
}

extern char g_aFileCreationPath[];

// FUNCTION: PMR 0x004762D0
void SetName_4762D0(const char* name)
{
    if (name)
        strcpy(g_aFileCreationPath, name);
    else
        g_aFileCreationPath[0] = 0;
}

void GetSystemTime(u32* a, u32* b, u32* c, u32* d, u32* e, u32* f, u32* g);

// FUNCTION: PMR 0x0047C790 // PSP: GetSystemDate(unsigned int*, unsigned int*, unsigned int*, unsigned int*, unsigned int*)
void GetSystemDate(u32* a, u32* b, u32* c, u32* d, u32* e)
{
    GetSystemTime(a, b, c, d, e, 0, 0);
}

class ProcessManager
{
public:
    void* GetProcess(u32 hash);
};

// FUNCTION: PMR 0x00477BE0
void IO::JoystickDI::FFEnable(bool on)
{
    if (m_17D)
    {
        if (!on)
            m_device->SendForceFeedbackCommand(2);
        m_17E = on;
    }
}

extern const char* g_keyNames[256];

// FUNCTION: PMR 0x00477420
const char* IO::KeyboardDI::GetButtonDownName() const
{
    for (u32 i = 0; i < 0x100; i++)
        if (GetButtonState(i))
            return g_keyNames[i];
    return 0;
}

void Func_475360(int v);

// FUNCTION: PMR 0x00475B70 // PSP: ? (auto pair strcmp wrong)
void Dispatch_475B70(int v)
{
    g_deviceLastError = 0;
    u32 mode = (s8)(v >> 16);
    if (mode > 0 && (mode <= 2 || mode == 11))
        Func_475360(v);
}

// FUNCTION: PMR 0x00476260
bool InitSlots_476260()
{
    Slot80D620* slot = (Slot80D620*)&g_files[0].m_18;
    for (int n = 4; n != 0; n--)
    {
        slot->m_0 = -1;
        slot++;
    }
    memset(&g_ProfileInfo, 0, sizeof(g_ProfileInfo));
    return true;
}

#if defined(_MSC_VER)
int Func_477460(u32 a);
int Func_4775F0(u32 a);

// FUNCTION: PMR 0x00476600
int CreateByType_476600(int type, u32 a)
#else
int Func_477460(const char* a);
int Func_4775F0(const char* a);

// FUNCTION: PMR 0x00476600
int CreateByType_476600(int type, const char* a)
#endif
{
    switch (type)
    {
    case 0:
        return Func_477460(a);
    case 2:
        return Func_4775F0(a);
    }
    return -1;
}

int Func_4754D0(char slot, size_t size, void* buf);
bool Func_4753C0(int v);
#if !defined(_MSC_VER)
bool SeekFile_4753C0(int handle, int offset, char mode);
#endif

// FUNCTION: PMR 0x00475BA0 // PSP: File_Read(int, int, void*)
int File_Read(int v, int size, void* buf)
{
    g_deviceLastError = 0;
    u32 mode = (s8)(v >> 16);
    if (mode > 0 && (mode <= 2 || mode == 11))
        return Func_4754D0((char)v, size, buf);
    return 0;
}

char Func_475540(int v, size_t a, const void* b);

// FUNCTION: PMR 0x00475BD0 // PSP: File_Write(int, int, const void*)
int File_Write(int v, u32 a, const void* b)
{
    g_deviceLastError = 0;
    u32 mode = (s8)(v >> 16);
    if (mode > 0 && (mode <= 2 || mode == 11))
        return Func_475540(v, a, b);
    return 0;
}

char Func_475290(__w64 unsigned int a);
char Func_475630(__w64 unsigned int a);

// FUNCTION: PMR 0x00475B30 // PSP: Memcard_PSP_DeleteProfile(const char*)
char Memcard_PSP_DeleteProfile(u32 mode, __w64 unsigned int a)
{
    g_deviceLastError = 0;
    if (!mode)
        mode = g_fileManagerDefaultDevice;
    switch (mode)
    {
    case 2:
        return Func_475290(a);
    case 11:
        return Func_475630(a);
    }
    return 0;
}

// FUNCTION: PMR 0x00475C10 // PSP: File_Seek(int, int, char)
#ifdef _MSC_VER
bool File_Seek(int v)
#else
bool File_Seek(int v, int pos, char whence)
#endif
{
    g_deviceLastError = 0;
    u32 mode = (s8)(v >> 16);
    if (mode > 0 && (mode <= 2 || mode == 11))
#if defined(_MSC_VER)
        return Func_4753C0(v);
#else
        return SeekFile_4753C0(v, pos, whence);
#endif
    return false;
}

// FUNCTION: PMR 0x00475C40
long Dispatch_475C40(int v)
{
    g_deviceLastError = 0;
    u32 mode = (s8)(v >> 16);
    if (mode > 0 && (mode <= 2 || mode == 11))
        return Tell_4755B0((char)v);
    return 0;
}

// FUNCTION: PMR 0x00474D80
bool KeyToChar_474D80(u32 key, char* out)
{
    bool r = false;
    if (key)
    {
        if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9'))
        {
            *out = (char)key;
            return true;
        }
        if (key == ' ')
        {
            *out = ' ';
            r = true;
        }
    }
    return r;
}

extern const char* g_joyInputNames[64];

// FUNCTION: PMR 0x004775F0
int FindName_4775F0(const char* name)
{
    for (u32 i = 0; i < 0x40; i++)
    {
        if (g_joyInputNames[i] && _stricmp(name, g_joyInputNames[i]) == 0)
            return i;
    }
    return -1;
}

struct MemcardDevice { u8 m_data[0x308]; };
// GLOBAL: PMR 0x0080DB60
MemcardDevice g_memcardDevice;
bool Func_40D700(MemcardDevice* b);

__declspec(noinline) int FileManager_GetDeviceStatus(u32 mode);

// FUNCTION: PMR 0x00474F70 // PSP: FileManager_GetDeviceStatus(unsigned int)
int FileManager_GetDeviceStatus(u32 mode)
{
    if (!mode)
        mode = g_fileManagerDefaultDevice;
    if (mode > 0)
    {
        if (mode > 2)
        {
            if (mode == 11)
                return 1;
        }
        else
            return Func_40D700(&g_memcardDevice) != 0;
    }
    return 0;
}

// FUNCTION: PMR 0x00476320 // PSP: FileManager_GetCRC32(unsigned int, const void*)
u32 FileManager_GetCRC32(u32 len, const void* data)
{
    const u8* p = (const u8*)data;
    u32 crc = 0;
    for (; len != 0; len--)
    {
        crc ^= *p++ << 24;
        for (int bit = 8; bit != 0; bit--)
        {
            u32 prev = crc;
            crc <<= 1;
            if ((int)prev < 0)
                crc ^= 0x04C11DB7;
        }
    }
    return crc;
}

struct ExtrapolatorStats { Vector m_0; Vector m_1; };
struct ExtrapolatorGUI { static void Draw(const ExtrapolatorStats& s); };

// FUNCTION: PMR 0x00474800 // PSP: static ExtrapolatorGUI::Draw(const ExtrapolatorStats&)
void ExtrapolatorGUI::Draw(const ExtrapolatorStats& s)
{
    Singleton<Gfx::GFX_Base>::pSingleton->DrawSphere(s.m_0, 2.5f, Color::blue, 0);
    Singleton<Gfx::GFX_Base>::pSingleton->DrawSphere(s.m_1, 2.5f, Color::red, 0);
}

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceFrequency(__int64* freq);
extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64* count);

extern "C" __declspec(dllimport) u32 __stdcall timeGetTime();
// FUNCTION: PMR 0x0047D170 // PSP: TimeGetTime
extern "C" u32 TimeGetTime()
{
    return timeGetTime();
}

struct Entry474AF0
{
    u32 m_0;
    __w64 unsigned int m_4;
    __w64 unsigned int m_8;
};

// Ring of entries; m_24 is the search cursor.
class C474AF0
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x20 : 0x1C];
    int m_count;
    Entry474AF0* m_entries;
    int m_cursor;
    int FindFree();
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C474AF0, m_count) == 0x20 && __builtin_offsetof(C474AF0, m_entries) == 0x28
              && __builtin_offsetof(C474AF0, m_cursor) == 0x30 && sizeof(Entry474AF0) == 0x18), "native DynamicObjectManager_Process view");
#endif

// FUNCTION: PMR 0x00474AF0
int C474AF0::FindFree()
{
    int start = m_cursor;
    do
    {
        if (m_entries[m_cursor].m_0 == 0 && m_entries[m_cursor].m_4 == 0)
            break;
        if (++m_cursor == m_count)
            m_cursor = 0;
    } while (m_cursor != start);
    return m_cursor;
}

// FUNCTION: PMR 0x004767F0
u32 IO::InputManagerPC::GetDeviceValue(int pad, int slot)
{
    JoystickDI* dev = &m_96D0.m_devices[m_pads[pad].GetDevicePort(slot)];
    if (dev->m_17C)
        return dev->m_128;
    return 0;
}

extern "C" __declspec(dllimport) u32 __stdcall WaitForSingleObject(void* h, u32 ms);
extern "C" __declspec(dllimport) int __stdcall ReleaseMutex(void* h);

struct __declspec(align(16)) Vec4A474C40 { float v[4]; };
struct Pose474C40 { float v[4]; };
class C44A980 { public: bool GetPose_44A980(Pose474C40* pose, Vec4A474C40* dir); };

class C474C40
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18();
    virtual void SetPose(Pose474C40* pose, Vec4A474C40* dir);
    u8 pad4[0x18 - 4];
    bool m_18;
    bool SyncFrom(C44A980* src);
};

// FUNCTION: PMR 0x00474C40
bool C474C40::SyncFrom(C44A980* src)
{
    Vec4A474C40 dir;
    Pose474C40 pose;
    if (src->GetPose_44A980(&pose, &dir))
    {
        SetPose(&pose, &dir);
        m_18 = true;
        return true;
    }
    return false;
}

struct ContentPathExt
{
    const char* m_name;
    const char* m_value;
    u32 m_8;
};
ContentPathExt g_contentPathExt[51] = {
    { "shape", "shapes", 0x0 },
    { "DXshape", "shapes\\DX", 0x0 },
    { "X360shape", "shapes\\X360", 0x0 },
    { "GLshape", "shapes\\GL", 0x0 },
    { "PS2shape", "shapes/PS2", 0x0 },
    { "PS3shape", "shapes\\PS3", 0x0 },
    { "NGCshape", "shapes/NGC", 0x0 },
    { "PSPshape", "shapes/PSP", 0x0 },
    { "gx", "geometries", 0x101 },
    { "gy", "geometries", 0x0 },
    { "gn", "geometries", 0x0 },
    { "go", "geometries", 0x0 },
    { "gd", "geometries", 0x0 },
    { "pl", "geometries", 0x0 },
    { "gp", "geometries", 0x0 },
    { "gdx9", "geometries", 0x0 },
    { "tga", "textures", 0x101 },
    { "btf", "textures", 0x0 },
    { "btp", "textures\\pc", 0x0 },
    { "btx", "textures\\xbox", 0x0 },
    { "bt360", "textures\\X360", 0x0 },
    { "wav", "sounds", 0x1 },
    { "vag", "sounds", 0x1 },
    { "mod", "sounds", 0x1 },
    { "it", "sounds", 0x1 },
    { "mid", "sounds", 0x1 },
    { "dls", "sounds", 0x1 },
    { "wx", "worlds", 0x1 },
    { "ttl", "worlds", 0x1 },
    { "mwx", "worlds", 0x1 },
    { "pth", "worlds", 0x1 },
    { "wat", "worlds", 0x1 },
    { "3tl", "worlds", 0x1 },
    { "sx", "", 0x1 },
    { "sxt", "", 0x1 },
    { "ani", "animations", 0x1 },
    { "mdl", "animations", 0x1 },
    { "anim", "animations", 0x1 },
    { "GLanim", "animations\\GL", 0x0 },
    { "DXanim", "animations\\DX", 0x0 },
    { "skel", "animations", 0x1 },
    { "sbm", "animations", 0x1 },
    { "GLskel", "animations\\GL", 0x0 },
    { "DXskel", "animations\\DX", 0x0 },
    { "fx", "FX", 0x0 },
    { "fxo", "FX", 0x0 },
    { "xvu", "FX", 0x0 },
    { "abc", "textures", 0x101 },
    { "bik", "movies\\Win32", 0x0 },
    { "pmf", "movies/PSP", 0x0 },
    { "thp", "movies\\NGC", 0x0 },
};
u32 g_fileManagerDefaultDevice = 2;
u32 g_totalContentExt = 51;

// FUNCTION: PMR 0x004769A0
const char* LookupName_4769A0(const char* name)
{
    for (u32 i = 0; i < g_totalContentExt; i++)
    {
        if (_stricmp(name, g_contentPathExt[i].m_name) == 0)
            return g_contentPathExt[i].m_value;
    }
    return 0;
}

bool g_runWhenInactive = true;

// FUNCTION: PMR 0x00475360
void CloseFile_475360(int handle)
{
    int i = (s8)handle;
    if (i >= 0 && i < 4 && g_files[i].m_18 == (s8)(handle >> 8))
    {
        fclose(g_pcFiles[i].m_file);
        g_pcFiles[i].m_file = 0;
        g_files[i].m_18 = -1;
    }
}

// FUNCTION: PMR 0x00475540
bool WriteFile_475540(int handle, size_t size, const void* buf)
{
    int i = (s8)handle;
    if (i >= 0 && i < 4 && g_files[i].m_18 == (s8)(handle >> 8))
    {
        if (fwrite(buf, size, 1, g_pcFiles[i].m_file) == 1)
        {
            g_files[i].m_pos += size;
            return true;
        }
        return false;
    }
    return false;
}

// FUNCTION: PMR 0x004753C0
bool SeekFile_4753C0(int handle, int offset, char mode)
{
    int i = (s8)handle;
    if (i >= 0 && i < 4 && g_files[i].m_18 == (s8)(handle >> 8))
    {
        if (mode == 1)
        {
            if (offset < 0)
            {
                if (g_files[i].m_pos + offset < 0)
                    offset = -g_files[i].m_pos;
            }
            else if (g_files[i].m_pos + offset > g_files[i].m_size)
                offset = g_files[i].m_size - g_files[i].m_pos;
            fseek(g_pcFiles[i].m_file, offset, SEEK_CUR);
            g_files[i].m_pos += offset;
            return true;
        }
        if (offset > g_files[i].m_size)
        {
            fseek(g_pcFiles[i].m_file, 0, SEEK_END);
            g_files[i].m_pos = 0;
            return true;
        }
        fseek(g_pcFiles[i].m_file, offset, SEEK_SET);
#if defined(_MSC_VER) && !defined(__clang__)
        g_files[i].m_pos = ftell(g_pcFiles[i].m_file);
#else
        g_files[i].m_pos = (int)ftell(g_pcFiles[i].m_file);
#endif
        return true;
    }
    return false;
}

struct KeyAlias
{
    const char* m_name;
    int m_code;
};
const char* g_keyNames[256] = {
    0, "ESCAPE", "1", "2", "3", "4", "5", "6",
    "7", "8", "9", "0", "MINUS", "EQUALS", "BACK", "TAB",
    "Q", "W", "E", "R", "T", "Y", "U", "I",
    "O", "P", "LBRACKET", "RBRACKET", "RETURN", "LCONTROL", "A", "S",
    "D", "F", "G", "H", "J", "K", "L", "SEMICOLON",
    "APOSTROPHE", "GRAVE", "LSHIFT", "BACKSLASH", "Z", "X", "C", "V",
    "B", "N", "M", "COMMA", "PERIOD", "SLASH", "RSHIFT", "MULTIPLY",
    "LMENU", "SPACE", "CAPITAL", "F1", "F2", "F3", "F4", "F5",
    "F6", "F7", "F8", "F9", "F10", "NUMLOCK", "SCROLL", "NUMPAD7",
    "NUMPAD8", "NUMPAD9", "SUBTRACT", "NUMPAD4", "NUMPAD5", "NUMPAD6", "ADD", "NUMPAD1",
    "NUMPAD2", "NUMPAD3", "NUMPAD0", "DECIMAL", 0, 0, "OEM_102", "F11",
    "F12", 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, "F13", "F14", "F15", 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    "KANA", 0, 0, "ABNT_C1", 0, 0, 0, 0,
    0, "CONVERT", 0, "NOCONVERT", 0, "YEN", "ABNT_C2", 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, "NUMPADEQUALS", 0, 0,
    "PREVTRACK", "AT", "COLON", "UNDERLINE", "KANJI", "STOP", "AX", "UNLABELED",
    0, "NEXTTRACK", 0, 0, "NUMPADENTER", "RCONTROL", 0, 0,
    "MUTE", "CALCULATOR", "PLAYPAUSE", 0, "MEDIASTOP", 0, 0, 0,
    0, 0, 0, 0, 0, 0, "VOLUMEDOWN", 0,
    "VOLUMEUP", 0, "WEBHOME", "NUMPADCOMMA", 0, "DIVIDE", 0, "SYSRQ",
    "RMENU", 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, "PAUSE", 0, "HOME",
    "UP", "PRIOR", 0, "LEFT", 0, "RIGHT", 0, "END",
    "DOWN", "NEXT", "INSERT", "DELETE", 0, 0, 0, 0,
    0, 0, 0, "LWIN", "RWIN", "APPS", "POWER", "SLEEP",
    0, 0, 0, "WAKE", 0, "WEBSEARCH", "WEBFAVORITES", "WEBREFRESH",
    "WEBSTOP", "WEBFORWARD", "WEBBACK", "MYCOMPUTER", "MAIL", "MEDIASELECT", 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
};
KeyAlias g_keyAliases[15] = {
    { "BACKSPACE", 14 },
    { "NUMPADSTAR", 55 },
    { "LALT", 56 },
    { "CAPSLOCK", 58 },
    { "NUMPADMINUS", 74 },
    { "NUMPADPLUS", 78 },
    { "NUMPADPERIOD", 83 },
    { "NUMPADSLASH", 181 },
    { "RALT", 184 },
    { "UPARROW", 200 },
    { "PGUP", 201 },
    { "LEFTARROW", 203 },
    { "RIGHTARROW", 205 },
    { "DOWNARROW", 208 },
    { "PGDN", 209 },
};

// FUNCTION: PMR 0x00477460
int KeyCodeFromName_477460(const char* name)
{
    u32 i;
    for (i = 0; i < 256; i++)
        if (g_keyNames[i] && _stricmp(name, g_keyNames[i]) == 0)
            return i;
    for (i = 0; i < 15; i++)
        if (g_keyAliases[i].m_name && _stricmp(name, g_keyAliases[i].m_name) == 0)
            return g_keyAliases[i].m_code;
    return -1;
}

extern "C" __declspec(dllimport) int __stdcall GetDiskFreeSpaceExA(const char* dir,
    unsigned __int64* avail, unsigned __int64* total, unsigned __int64* totalFree);
extern char g_aFileCreationPath[];

__declspec(noinline) bool GetDiskSpace_4755D0(u32 mode, unsigned __int64* freeBytes,
    unsigned __int64* totalBytes);

// FUNCTION: PMR 0x004755D0
bool GetDiskSpace_4755D0(u32 mode, unsigned __int64* freeBytes, unsigned __int64* totalBytes)
{
    bool r = false;
    unsigned __int64 avail, total, totalFree;
    if (GetDiskFreeSpaceExA(g_aFileCreationPath, &avail, &total, &totalFree) != 0)
    {
        *freeBytes = totalFree;
        *totalBytes = total;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x00475A60 // PSP: FileManager_DoesDeviceHaveEnoughFreeSpace(unsigned int, unsigned int)
bool FileManager_DoesDeviceHaveEnoughFreeSpace(u32 mode, u32 needed)
{
    if (!mode)
        mode = g_fileManagerDefaultDevice;
    if (mode > 0 && (mode <= 2 || mode == 11))
    {
        unsigned __int64 freeBytes, totalBytes;
        GetDiskSpace_4755D0(mode, &freeBytes, &totalBytes);
        if (freeBytes >= needed)
            return true;
    }
    return false;
}

// FUNCTION: PMR 0x00476790
const char* IO::InputManagerPC::GetDeviceName(int pad, int slot)
{
    InputSet& p = m_pads[pad];
    switch (p.GetDeviceType(slot))
    {
    case 2:
        JoystickDI* dev = &m_96D0.m_devices[p.GetDevicePort(slot)];
        if (dev->m_17C)
            return dev->m_productName;
    }
    return 0;
}

// FUNCTION: PMR 0x004754D0
size_t ReadFile_4754D0(char slot, size_t size, void* buf)
{
    if (!size)
        return 1;
    if (g_files[slot].m_pos + (int)size <= g_files[slot].m_size)
    {
        size_t r = fread(buf, 1, size, g_pcFiles[slot].m_file);
        g_files[slot].m_pos += size;
        return r;
    }
    return 0;
}

int Func_475000(u32 mode, __w64 unsigned int a, u32 b, __w64 unsigned int c);
int Func_475790(u32 mode, __w64 unsigned int a, u32 b, __w64 unsigned int c);

// FUNCTION: PMR 0x00475AC0 // PSP: File_Open(unsigned int, const char*, unsigned int, int*)
int File_Open(u32 mode, __w64 unsigned int a, u32 b, __w64 unsigned int c)
{
    g_deviceLastError = 0;
    if (!mode)
        mode = g_fileManagerDefaultDevice;
    if (FileManager_GetDeviceStatus(mode) && mode > 0)
    {
        if (mode > 2)
        {
            if (mode == 11)
                return Func_475790(11, a, b, c);
        }
        else
            return Func_475000(mode, a, b, c);
    }
    return -1;
}

struct Reader47E010
{
    const char* m_escapes;
    const char* m_4;
    const char* m_8;
    const char* m_begin;
    const char* m_end;
    __declspec(noinline) char Read(const char** cursor);
    struct Token ReadQuoted(const char** cursor);
    struct Token ReadPlain(const char** cursor);
    struct Token Next(const char** cursor);
    static bool InSet(const char* set, char c)
    {
        for (int i = 0; set[i]; i++)
        {
            if (set[i] == c)
                return true;
        }
        return false;
    }
    bool IsDelim(char c) { return InSet(m_4, c); }
    bool IsQuote(char c) { return InSet(m_8, c); }
};

struct Token
{
    const char* begin;
    const char* end;
    Token() {}
    Token(const char* b, const char* e) : begin(b), end(e) {}
};

// FUNCTION: PMR 0x0047E070
Token Reader47E010::ReadQuoted(const char** cursor)
{
    char q = **cursor;
    const char* end = m_end;
    Token t;
    t.end = 0;
    const char* p = *cursor + 1;
    t.begin = p;
    while (p != end)
    {
        if (*p == q)
        {
            *cursor = p + 1;
            t.end = p;
            return t;
        }
        if (!Read(&p))
            break;
    }
    return Token(0, 0);
}

// FUNCTION: PMR 0x0047E100
Token Reader47E010::ReadPlain(const char** cursor)
{
    Token t(*cursor, *cursor);
    const char* p = *cursor;
    while (p != m_end)
    {
        if (InSet(m_4, *p))
            break;
        if (!Read(&p))
            return Token(0, 0);
        *cursor = p;
        t.end = p;
    }
    return t;
}

// FUNCTION: PMR 0x0047E190
Token Reader47E010::Next(const char** cursor)
{
    while (*cursor != m_end)
    {
        if (!InSet(m_4, **cursor))
            break;
        (*cursor)++;
    }
    if (*cursor != m_end)
    {
        if (InSet(m_8, **cursor))
            return ReadQuoted(cursor);
        return ReadPlain(cursor);
    }
    return Token(0, 0);
}

class CSpan47E230
{
public:
    const char* m_begin;
    const char* m_end;
    const char* m_cur;
    const char* m_textEnd;
    const char* m_escapes;
    const char* m_14;
    const char* m_18;
    void CopyTo(char* out, u32 size);
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(CSpan47E230, m_escapes) == 0x20, "CmdLine.cpp's CSpan47E230 natively");
#endif

// FUNCTION: PMR 0x0047E230
void CSpan47E230::CopyTo(char* out, u32 size)
{
    if (size > 0)
    {
        Reader47E010 r = { m_escapes, m_18, m_14, m_begin, m_end };
        const char* p = m_begin;
        u32 i = 0;
        for (; i < size - 1 && p != m_end; i++)
        {
            char c = r.Read(&p);
            if (!c)
                break;
            out[i] = c;
        }
        out[i] = 0;
    }
}

// Command-line switches: -nosound, -s <w>x<h> (must be a listed mode), -b <16|32>, -w (windowed).
extern "C" int __cdecl atoi(const char* s);
struct VideoMode47C5B0 { int m_width; int m_height; int m_8; };
VideoMode47C5B0 g_videoModes[9] = {
    { 640, 480, 32 },
    { 800, 600, 32 },
    { 1024, 768, 32 },
    { 1280, 800, 32 },
    { 1280, 1024, 32 },
    { 1600, 900, 32 },
    { 1600, 1200, 32 },
    { 1920, 1200, 32 },
    { 2560, 1600, 32 },
};
bool g_noSound;
int g_cfgWidth;
int g_cfgHeight;
int g_cfgBpp;
bool g_cfgFullscreen;

// FUNCTION: PMR 0x0047C5B0
void ParseOption_47C5B0(const char* name, const char* value)
{
    if (_stricmp(name, "nosound") == 0) {
        g_noSound = true;
        return;
    }
    if (_stricmp(name, "s") == 0) {
        int w = atoi(value);
        int h = 0;
        const char* x = strstr(value, "x");
        if (x || (x = strstr(value, "X")) != 0)
            h = atoi(x + 1);
        for (u32 i = 0; i < 9; i++) {
            if (g_videoModes[i].m_width == w && g_videoModes[i].m_height == h) {
                g_cfgHeight = h;
                g_cfgWidth = w;
                return;
            }
        }
    } else if (_stricmp(name, "b") == 0) {
        int bpp = atoi(value);
        if (bpp == 16 || bpp == 32) {
            g_cfgBpp = bpp;
            return;
        }
    } else if (_stricmp(name, "w") == 0) {
        g_cfgFullscreen = false;
        return;
    }
}

// Display settings from the INI file: resolution "WxH", window position "X,Y", bit depth (16 or
// 32), and the movie / shadow switches.
class Ini47C950
{
public:
    const char* GetString(const char* section, const char* key, const char* def);
    bool GetBool(const char* section, const char* key, bool def);
};
extern "C" unsigned long __cdecl strtoul(const char* s, char** end, int base);
int g_cfgPosX;
int g_cfgPosY;
extern bool g_noMovies;
extern bool g_noShadows;

// FUNCTION: PMR 0x0047C950
void LoadDisplaySettings_47C950()
{
    const char* s = ((Ini47C950*&)Singleton<INIParser>::pSingleton)->GetString("Display Settings", "Resolution", "640x480");
    int w = atoi(s);
    int h;
    if (w)
    {
        h = 0;
        const char* x = strstr(s, "x");
        if (x || (x = strstr(s, "X")) != 0)
            h = atoi(x + 1);
    }
    else
    {
        w = 640;
        h = 480;
    }
    g_cfgWidth = w;
    g_cfgHeight = h;
    s = ((Ini47C950*&)Singleton<INIParser>::pSingleton)->GetString("Display Settings", "Position", "0,0");
    int px = atoi(s);
    int py;
    if (px)
    {
        py = 0;
        const char* c = strstr(s, ",");
        if (c)
            py = atoi(c + 1);
    }
    else
    {
        px = 0;
        py = 0;
    }
    g_cfgPosX = px;
    g_cfgPosY = py;
    s = ((Ini47C950*&)Singleton<INIParser>::pSingleton)->GetString("Display Settings", "BitDepth", 0);
#if defined(_MSC_VER) && !defined(__clang__)
    const int& b = s ? strtoul(s, 0, 10) : 32;
#else
    const int& b = s ? (int)strtoul(s, 0, 10) : 32;
#endif
    int bpp = b;
    if (bpp != 16)
        bpp = 32;
    g_cfgBpp = bpp;
    g_noMovies = !((Ini47C950*&)Singleton<INIParser>::pSingleton)->GetBool("Display Settings", "Movies", true);
    g_noShadows = !((Ini47C950*&)Singleton<INIParser>::pSingleton)->GetBool("Display Settings", "Shadows", true);
}

extern "C" __declspec(dllimport) void* __stdcall CreateWindowExA(u32 exStyle, const char* cls,
    const char* name, u32 style, int x, int y, int w, int h, void* parent, void* menu,
    void* inst, void* param);
extern "C" __declspec(dllimport) int __stdcall SetWindowPos(void* hwnd, void* after, int x, int y,
    int cx, int cy, u32 flags);
class Renderer47CAB0
{
public:
    int Open(int w, int h, float aspect, int depth, int fullscreen, const char* title,
             void** hwndOut);
};
void* g_renderHwnd;
void* g_fmvHwnd;
void* g_mainHwnd;
int g_openResult = -1;
extern char g_windowTitle[];

// FUNCTION: PMR 0x0047CAB0
bool CreateWindows_47CAB0()
{
    g_renderHwnd = 0;
    g_mainHwnd = 0;
    int w = g_cfgWidth;
    int h = g_cfgHeight;
    int fs = g_cfgFullscreen;
    g_openResult = ((Renderer47CAB0*&)Singleton<Gfx::GFX_Base>::pSingleton)->Open(w, h, 0.75f, (u8)g_cfgBpp, fs, g_windowTitle, &g_renderHwnd);
    g_mainHwnd = g_renderHwnd;
    if (g_openResult < 0)
        return false;
    if (g_cfgFullscreen)
        g_fmvHwnd = CreateWindowExA(0, g_windowTitle, "fmv win", 0x80000008, 0, 0, g_cfgWidth, g_cfgHeight, 0, 0, 0, 0);
    else
    {
        g_fmvHwnd = CreateWindowExA(0, g_windowTitle, "fmv win", 0xCF0000, 0, 0, 0, 0, 0, 0, 0, 0);
        SetWindowPos(g_mainHwnd, 0, g_cfgPosX, g_cfgPosY, 0, 0, 5);
    }
    Singleton<Gfx::GFX_Base>::pSingleton->SetTextureFilter((Gfx::TextureFilter)4);
    ShowCursor(0);
    ShowCursor(0);
    return true;
}

struct FadeRange474DF0 { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; float m_near; float m_far; };
class __declspec(align(16)) CVec4A474DF0
{
public:
    float x, y, z, w;
    CVec4A474DF0& operator=(const CVec4A474DF0& o);
};

// FUNCTION: PMR 0x00474DF0 // PSP: LensFlare_BuildScreenXY(Vector*, float, float, int, int, Script_Flare*, float*, float*, float*, int*, int*)
bool LensFlare_BuildScreenXY(const CVec4A474DF0& v, float cx, float cy, int w, int h, const FadeRange474DF0* range,
                            float* outX, float* outY, float* outSize, int* dx, int* dy)
{
    bool ok = true;
    CVec4A474DF0 p;
    p = v;
    float inv = 1.0f / p.z;
    float x = (-(p.x * cx)) * inv;
    x += cx;
    float y = (p.y * cy) * inv;
    y += cy;
    if (x < -50.0f || w + 50.0f < x || y < -50.0f || y > h + 50.0f)
        ok = false;
    else
    {
        float size = 64.0f;
        if (p.z > range->m_near)
        {
            size = 64.0f - (p.z - range->m_near) / (range->m_far - range->m_near) * 64.0f;
            if (size <= 0.0f)
                ok = false;
        }
        if (ok)
        {
            *dx = (int)(x - cx);
            *dy = (int)(y - cy);
            y = 480.0f - y;
        }
        *outSize = size;
    }
    *outX = x;
    *outY = y;
    return ok;
}

struct Align473B60 { u8 pad0[0x24]; float m_x; float m_y; };   // 0 = centre, 1 = far edge
struct Panel473B60
{
    u8 pad0[0x230];
    Align473B60* m_align;
    u8 pad234[0x2D0 - 0x234];
    float m_w;
    float m_h;
    u8 pad2D8[0x300 - 0x2D8];
    float m_x;
    float m_y;
};
struct Item473B60
{
    u8 pad0[0x15C];
    Panel473B60* m_panel;
    int m_time;
};
struct Xform473B60 { u8 pad0[0x30]; float m_pos[4]; };
class PMR_VIEW_ALIGN16 Sprite473B60
{
public:
    virtual void V0(); virtual void V1();
    virtual Xform473B60* GetXform();
    u8 pad4[PMR_THING_FLAGS - sizeof(void*)];
    u32 m_flags;
    u8 pad34[PMR_THING_SLAVEMATRIX - PMR_THING_FLAGS - 4];
    Xform473B60 m_local;
    u8 padF0[PMR_THING_END - PMR_THING_SLAVEMATRIX - 0x40];
    __w64 unsigned int m_130;
    u8 pad134[PMR_VIEW_SIZE(0x217 - 0x134, 0x267 - 0x180)];
    u8 m_217;
    float m_218;
    u8 pad21C;
    u8 m_visible;
    u8 pad21E[PMR_VIEW_SIZE(0x240 - 0x21E, 0x290 - 0x26E)];
    void Move(int a);
    bool TestFlag(int bit) { return ((m_flags >> bit) & 1) != 0; }
};
struct SpriteList473B60 { u8 pad0[PMR_THINGTYPE_THINGS]; Sprite473B60* m_items; u8 pad1C[2]; u16 m_count; };   // (ThingTypeData of Thing_RadarBlip)
struct Things473B60 { SpriteList473B60* GetThingTypeData(u32 key); };
struct Pause473B60 { u8 IsGamePaused(); };
class Interface473B60
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void Place(Item473B60* item, void* owner, u32 layer, float x, float y);
};

float RandomAdd(float base, float range);
int RandomAdd_s32(int base, int range);
struct Curve470C20 { u32 m_0; u32 m_4; };
void ExtractColorKey(Curve470C20* c, void* out, int t);
void ExtractScaleKey(Curve470C20* c, void* out, int t);

struct Emit470C20
{
    u16 m_0;
    u8 pad2[6];
    int m_lifeMin;
    int m_lifeRange;
    u8 pad10[8];
    float m_speedMin;
    float m_speedRange;
    float m_spinMin;
    float m_spinRange;
    u8 pad28[4];
    Curve470C20 m_color;
    Curve470C20 m_size;
};
struct EmitDef470C20 { u8 pad0[8]; int m_spread; u32 m_count; Emit470C20* m_emits; };
struct Particle470C20
{
    int m_life;
    u8 pad4[4];
    float m_x, m_y;
    float m_vx, m_vy;
    u8 m_color[0x24];
    u8 m_rgba[4];
    u8 pad40[4];
    u8 m_44;
    u8 pad45[0x50 - 0x45];
    float m_size[3];
    u8 pad5C[0x74 - 0x5C];
    u8 m_74;
    u8 pad75[0x80 - 0x75];
    float m_spin;
    u32 m_84;
    u32 m_88;
    Emit470C20* m_emit;
    u16 m_90;
    u8 m_flip;
};
class Pool470C20 { public: Particle470C20* GetFreeEmitterParticle(); };

struct Layout470C20 { u8 pad0[0x18]; u32 m_18; u8 pad1C[0x24 - 0x1C]; float m_alignX; };
class Renderer470C20 { public: void Measure(const char* text, int font, u32 size, float* w, float* h); };

class Elem470C20
{
public:
    u32 m_0;
    u8 pad4[0x64 - 4];
    const char* m_text;
    u8 pad68[0x71 - 0x68];
    u8 m_font;
    u8 pad72[0x80 - 0x72];
    char m_buf[0x80];
    u8 pad100[0x200 - 0x100];
    int m_kind;
    u8 pad204[0x208 - 0x204];
    u8 m_hidden;
    u8 pad209[0x21C - 0x209];
    int m_mode;
    u8 pad220[0x22C - 0x220];
    EmitDef470C20* m_def;
    Layout470C20* m_layout;
    Elem470C20* m_parent;
    u8 pad238[0x250 - 0x238];
    u32 m_250;
    u8 pad254[0x2D0 - 0x254];
    float m_scale;
    u8 pad2D4[0x300 - 0x2D4];
    float m_x, m_y, m_z;
    u8 pad30C[0x330 - 0x30C];
    float m_angle;
};
struct Slot470C20 { u8 pad0[0xC]; Elem470C20* m_owner; };

// FUNCTION: PMR 0x0047E010 // STANDIN: volatile view of the cursor parameter
char Reader47E010::Read(const char** cursor)
{
    const char* p = *cursor;
    const char* end = m_end;
    if (p == end)
        return 0;
    else if (!InSet(m_escapes, *p))
    {
        const char* q = *(const char* volatile*)cursor;
        char c = *q;
        *cursor = q + 1;
        return c;
    }
    else
    {
        p++;
        if (p == end)
            return 0;
        *cursor = p + 1;
        return *p;
    }
}

// FUNCTION: PMR 0x0047DDB0
int FindBit47DDB0(const u8* bits, int lo, int hi, u8 value)
{
    u8 skip = value ? 0 : 0xFF;
    u32 last = ((hi - lo + 8) >> 3) - 1;
    u32 i = 0;
    do
    {
        if (bits[i] != skip)
        {
            if (i > last)
                break;
            u8 b = bits[i];
            u32 n;
            if (i == last)
                n = (hi - lo + 1) & 7;
            else
                n = 8;
            i <<= 3;
            n += i;
            for (; i < n; i++)
            {
                if ((b & 1) == value)
                    return i + lo;
                b >>= 1;
            }
            break;
        }
        i++;
    } while (i <= last);
    return lo - 1;
}

#if !defined(_MSC_VER)
static_assert(sizeof(Sprite473B60) == PMR_SIZEOF_Thing_RadarBlip && __builtin_offsetof(Sprite473B60, m_local) == 0x120 && __builtin_offsetof(Sprite473B60, m_130) == 0x178
              && __builtin_offsetof(Sprite473B60, m_217) == 0x267 && __builtin_offsetof(Sprite473B60, m_visible) == 0x26D && __builtin_offsetof(SpriteList473B60, m_count) == 0x32,
              "unit_00470000.cpp: Thing_RadarBlip views");
#endif
