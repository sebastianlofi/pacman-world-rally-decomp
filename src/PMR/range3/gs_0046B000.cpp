#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/NetTrace.h"
#include "pmr/Color.h"
#include <string.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "pmr/Singleton.h"
#include "pmr/InputDevice.h"
#include "pmr/InputDeviceDI.h"   // IO::JoystickDI (FFCreateEffect)
#include "pmr/MatchMaker.h"
#include "pmr/ThingManager_Process.h"

u32 HostToNet_4AEF00(u32 v);

struct ISocket46B7B0
{
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void Send(const void* data, u32 size);
};

class C46B7B0
{
public:
    u8 pad0[0x10];
    ISocket46B7B0* m_socket;
    void SendPair(u32 a, u32 b);
};

// FUNCTION: PMR 0x0046B7B0
void C46B7B0::SendPair(u32 a, u32 b)
{
    char buf[8];
    *(u32*)&buf[0] = HostToNet_4AEF00(a);
    *(u32*)&buf[4] = HostToNet_4AEF00(b);
    m_socket->Send(buf, sizeof(buf));
}

struct IArchive49CD80
{
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); virtual void V9(); virtual void V10();
    virtual void WriteF32(float v, char** cursor);
    virtual void WriteU32(u32 v, char** cursor);
    virtual void WriteU16(u16 v, char** cursor);
    virtual void WriteS16(s16 v, char** cursor);
    virtual void WriteU8(u8 v, char** cursor);
};
namespace sbi { namespace net { class MessageFormatter; class Message { public: static MessageFormatter* GetFormatter(); }; } }

struct ISocket49CD80
{
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2();
#if defined(_MSC_VER)
    virtual void SendTo(u8 channel, const u32* addr, const char* data, size_t size, u32 reliable);
#else
    virtual void SendTo(u8 channel, struct ClientSet49CD80* clients, const char* data, size_t size, u32 reliable);   // Message::Send (ClientSet&)
#endif
};

struct Body49CBC0
{
    u8 data[0x34];
    void Write(char** cursor, IArchive49CD80* ar);
};

struct ClientSet49CD80 { u32 m_valid; u32 m_mask; };
class C49CD80
{
public:
    u32 m_0;
    Body49CBC0 m_4;
#if defined(_MSC_VER)
    void Send(ISocket49CD80* socket, u32 addr, u32 unused);
#else
    void Send(ISocket49CD80* socket, ClientSet49CD80 clients);
#endif
};

// Serialise into a local packet buffer and send it on channel 3.
#if !defined(_MSC_VER)
void C49CD80::Send(ISocket49CD80* socket, ClientSet49CD80 clients)
#else
// FUNCTION: PMR 0x0049CD80
void C49CD80::Send(ISocket49CD80* socket, u32 addr, u32 unused)
#endif
{
    char buf[0x38];
    char* p = buf;
    IArchive49CD80* ar = (IArchive49CD80*)sbi::net::Message::GetFormatter();
    ar->WriteU32(m_0, &p);
    m_4.Write(&p, ar);
#if defined(_MSC_VER)
    socket->SendTo(3, &addr, buf, p - buf, 1);
#else
    socket->SendTo(3, &clients, buf, p - buf, 1);
#endif
}

const char* LookupName_4769A0(const char* ext);
extern "C" int __cdecl remove(const char* path);

__declspec(noinline) bool FileExists_475290(const char* path);

// FUNCTION: PMR 0x00475290
bool FileExists_475290(const char* path)
{
    char full[260];
    const char* ext = strrchr(path, '.');
    if (ext)
    {
        const char* dir = LookupName_4769A0(ext + 1);
        if (dir)
        {
            strcpy(full, dir);
            strcat(full, "/");
            strcat(full, path);
            path = full;
        }
    }
    return remove(path) != -1;
}

// FUNCTION: PMR 0x0046B280 // PSP: GameSession::Reset()
void GameSession::Reset()
{
    char name[32] = "";
    memcpy(&m_endPoint, name, sizeof(m_endPoint));
    m_updated = true;
    m_sampleCount = 0;
    m_latency = 0;
    m_avgLatency = 501.0f;
}

// FUNCTION: PMR 0x0046B5C0 // PSP: MatchMaker::OnGameSessionFound(const sbi::net::GameSession&)
void MatchMaker::OnGameSessionFound(const sbi::net::GameSession& session)
{
    if (m_count >= 20)
        return;
    GameSession* found = 0;
    u32 i;
    for (i = 0; i < m_count; i++)
    {
        if (m_sessions[i].GetEndPoint() == session.GetEndPoint())
            found = &m_sessions[i];
    }
    if (found)
    {
        found->Update(session);
        return;
    }
    for (i = 0; i < m_count; i++)
    {
        if (strcmp(session.GetName(), m_sessions[i].GetName()) > 0)
            break;
    }
    for (u32 j = m_count; j > i; j--)
        m_sessions[j] = m_sessions[j - 1];
    m_sessions[i].Reset();
    m_sessions[i].Update(session);
    m_count++;
}

// FUNCTION: PMR 0x0046B9A0 sym=??0GameSession@@QAE@ABV0@@Z
void CopyPeer_46B9A0(GameSession* dst, const GameSession& src)
{
    new (dst) GameSession(src);
}

// FUNCTION: PMR 0x0046BA50 sym=??4GameSession@@QAEAAV0@ABV0@@Z
void AssignPeer_46BA50(GameSession& dst, const GameSession& src)
{
    dst = src;
}

// FUNCTION: PMR 0x0046B800 // PSP: MatchMaker::PackSessions()
void MatchMaker::PackSessions()
{
    GameSession* end = &m_sessions[m_count];
    GameSession* p = m_sessions;
    GameSession* q = p;
    while (p != end)
    {
        q++;
        if (p->m_avgLatency >= 500.0f)
        {
#if defined(_MSC_VER) && !defined(__clang__)
            m_count = p - m_sessions;
#else
            m_count = (u32)(p - m_sessions);
#endif
            for (; q != end; q++)
            {
                if (!(q->m_avgLatency >= 500.0f))
                {
                    GameSession t(*p);
                    *p = *q;
                    *q = t;
#if defined(_MSC_VER) && !defined(__clang__)
                    m_count = q - m_sessions;
#else
                    m_count = (u32)(q - m_sessions);
#endif
                    break;
                }
            }
        }
        p = q;
    }
}

struct ElemOpts49D1C0
{
    u32 m_0;
    u32 m_4;
    u32 m_8;
    char m_C[4];
    ElemOpts49D1C0() { m_0 = 0; m_C[0] = 0; m_4 = 0; }
};

struct ILayout49D1C0
{
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~ILayout49D1C0();
#endif
    virtual void Add(u32 type, u32 offset, u32 count, ElemOpts49D1C0* opts);
};

struct ILayoutFactory49D1C0
{
#if defined(_MSC_VER)
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void Register(ILayout49D1C0* layout);
#else
    virtual ~ILayoutFactory49D1C0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual int Register(ILayout49D1C0* layout);
#endif
    virtual void V6();
    virtual ILayout49D1C0* Create(const char* name, u32 stride);
};
#if defined(_MSC_VER)
typedef void C49D1C0_Handle;
typedef u32 C49D1C0_Unused;
#else
typedef int C49D1C0_Handle;
typedef void* C49D1C0_Unused;
#endif
struct NetCritterData { static C49D1C0_Handle Register(C49D1C0_Unused unused, ILayoutFactory49D1C0* factory); };

// FUNCTION: PMR 0x0049D1C0 // PSP: static NetCritterData::Register(NetTypes*, sbi::net::Engine*)
C49D1C0_Handle NetCritterData::Register(C49D1C0_Unused unused, ILayoutFactory49D1C0* factory)
{
    ILayout49D1C0* l = factory->Create("critter", 0x1C);
    ElemOpts49D1C0 o;
    l->Add(5, 0, 1, &o);
    o.m_4 = 1;
    l->Add(6, 4, 1, &o);
    l->Add(1, 8, 1, &o);
    l->Add(1, 9, 1, &o);
    l->Add(1, 10, 1, &o);
    l->Add(1, 11, 1, &o);
    l->Add(2, 12, 3, &o);
    l->Add(2, 15, 3, &o);
    l->Add(2, 18, 3, &o);
    l->Add(3, 22, 1, &o);
    l->Add(3, 24, 1, &o);
    l->Add(3, 26, 1, &o);
#if defined(_MSC_VER)
    factory->Register(l);
#else
    return factory->Register(l);
#endif
}

// GLOBAL: PMR 0x0080D7D0
char g_aFileCreationPath[260];
struct _ProfileInfo
{
    char m_dir[0x40];
    char m_name[0x10C];
};
// GLOBAL: PMR 0x0080D680
_ProfileInfo g_ProfileInfo;

// FUNCTION: PMR 0x00475630
bool SaveExists_475630(const char* name)
{
    char path[256];
    strcpy(path, g_aFileCreationPath);
    strcat(path, "\\");
    strcat(path, g_ProfileInfo.m_dir);
    strcat(path, "\\");
    strcat(path, g_ProfileInfo.m_name);
    strcat(path, "\\");
    strcat(path, name);
    strcat(path, ".sav");
    return FileExists_475290(path);
}

struct Guid477C40
{
    u32 Data1;
    u16 Data2;
    u16 Data3;
    u8 Data4[8];
};
// DirectInput GUIDs (dxguid.lib / dinput8.lib data, not game data).
extern "C" const Guid477C40 GUID_ConstantForce;
extern "C" const Guid477C40 GUID_Sine;
extern "C" const Guid477C40 GUID_Square;
extern "C" const Guid477C40 GUID_Triangle;
extern "C" const Guid477C40 GUID_SawtoothUp;
extern "C" const Guid477C40 GUID_SawtoothDown;
extern "C" const Guid477C40 GUID_Spring;
extern "C" const Guid477C40 GUID_Damper;
long CreateEffect_478B10(IDIEffect** out, IDIDevice** device, u32 flags, u32 samplePeriod, u32 gain,
                         u32 trigger, u32 triggerRepeat, u32 axes, u32 axis0, u32 axis1, const Guid478400* guid);

// FUNCTION: PMR 0x00477C40
u32 IO::JoystickDI::FFCreateEffect(FF::EffectType type)
{
    Guid477C40 guid;
    switch (type)
    {
    case 0: guid = GUID_ConstantForce; break;
    case 1: guid = GUID_Sine; break;
    case 2: guid = GUID_Square; break;
    case 3: guid = GUID_Triangle; break;
    case 4: guid = GUID_SawtoothUp; break;
    case 5: guid = GUID_SawtoothDown; break;
    case 6: guid = GUID_Spring; break;
    case 7: guid = GUID_Damper; break;
    }
    for (u32 i = 0; i < 15; i++)
    {
        if (!m_effects[i].m_effect)
        {
            u32 flags = (m_180 == 2 ? 0x20 : 0x10) | 2;
            if (CreateEffect_478B10(&m_effects[i].m_effect, &m_device, flags, 0, 10000, -1, 0, m_180, 0, 4, (const Guid478400*)&guid) >= 0)
            {
                m_effects[i].m_type = type;
                m_effects[i].m_time = 0;
                return i;
            }
            return -1;
        }
    }
    return -1;
}

// ---- WinMain ----
struct HINSTANCE__;
struct HWND__;
struct DevModeA47CF20
{
    char dmDeviceName[32];
    u16 dmSpecVersion;
    u16 dmDriverVersion;
    u16 dmSize;
    u16 dmDriverExtra;
    u32 dmFields;
    u8 dmUnion[16];
    s16 dmColor;
    s16 dmDuplex;
    s16 dmYResolution;
    s16 dmTTOption;
    s16 dmCollate;
    char dmFormName[32];
    u16 dmLogPixels;
    u32 dmBitsPerPel;
    u32 dmPelsWidth;
    u32 dmPelsHeight;
    u32 dmDisplayFlags;
    u32 dmDisplayFrequency;
    u32 dmICM[8];
};
struct StickyKeys47CF20 { u32 cbSize; u32 dwFlags; };
struct Msg47CF20 { HWND__* hwnd; u32 message; u32 wParam; u32 lParam; u32 time; int x, y; };

extern "C" __declspec(dllimport) void* __stdcall LoadLibraryA(const char* name);
extern "C" __declspec(dllimport) int __stdcall FreeLibrary(void* module);
extern "C" __declspec(dllimport) int __stdcall MessageBoxA(HWND__* wnd, const char* text, const char* caption, u32 type);
extern "C" __declspec(dllimport) int __stdcall EnumDisplaySettingsA(const char* device, u32 mode, DevModeA47CF20* dm);
extern "C" __declspec(dllimport) int __stdcall SystemParametersInfoA(u32 action, u32 param, void* pv, u32 winIni);
extern "C" __declspec(dllimport) int __stdcall SHGetSpecialFolderPathA(HWND__* wnd, char* path, int csidl, int create);
extern "C" __declspec(dllimport) long __stdcall CoInitializeEx(void* reserved, u32 coInit);
extern "C" __declspec(dllimport) int __stdcall PeekMessageA(Msg47CF20* msg, HWND__* wnd, u32 min, u32 max, u32 remove);
extern "C" __declspec(dllimport) int __stdcall TranslateMessage(const Msg47CF20* msg);
extern "C" __declspec(dllimport) long __stdcall DispatchMessageA(const Msg47CF20* msg);

struct ICmdLine47CF20
{
    virtual void V0(); virtual void V1();
    virtual bool HasArg(const char* name);
};
namespace sbi { class CmdLine { public: static CmdLine* s_pInstance; }; }
void InitCommandLine_47C580(const char* cmdLine);
void OpenLog_45B1F0();
void SetSaveRoot_4762D0(const char* path);
void ParseCommandLine_47C7F0(const char* cmdLine);
int CreateMainWindow_47CE70();
int InitRenderer_4B80D0(void* a, void* b);
#if defined(_MSC_VER)
bool GameInit_4143B0(int a);
#else
bool GameInit_4143B0(struct DemoModeSettings* a);
#endif
bool GameTick_4143E0();
void GameShutdown_4143F0();
void Shutdown_47C700();
extern char g_windowTitle[];
// GLOBAL: PMR 0x0080DE88
u8 g_80DE88[0x200];
extern bool g_runWhenInactive;
extern HINSTANCE__* g_hInstance;
// GLOBAL: PMR 0x0080DE80
int g_showCmd;
// GLOBAL: PMR 0x0080E0B0
void* g_binkDll;
extern int g_cfgWidth;
extern int g_cfgHeight;
extern int g_cfgBpp;
extern int g_cfgPosX;
extern int g_cfgPosY;
extern bool g_cfgFullscreen;
// GLOBAL: PMR 0x0080DE7D
bool g_noMovies;
// GLOBAL: PMR 0x0080DE7E
bool g_noShadows;

// FUNCTION: PMR 0x0047CF20
extern "C" int __stdcall WinMain(HINSTANCE__* instance, HINSTANCE__* prev, char* cmdLine, int showCmd)
{
    InitCommandLine_47C580(cmdLine);
    if (((ICmdLine47CF20*&)sbi::CmdLine::s_pInstance)->HasArg("logfile"))
        OpenLog_45B1F0();
    void* d3d = LoadLibraryA("D3D8.DLL");
    if (!d3d)
    {
        MessageBoxA(0, "This game requires Microsoft DirectX version 8.0 or greater to be installed in order to run on this computer.",
                    "Error", 0x10);
        return 0;
    }
    FreeLibrary(d3d);
    DevModeA47CF20 dm;
    EnumDisplaySettingsA(0, (u32)-1, &dm);
    if (dm.dmBitsPerPel == 8)
    {
        MessageBoxA(0, "This game requires the color depth to be 16 or 32 bit. Please adjust the color settings under display properties.",
                    "Error", 0x10);
        return 0;
    }
    StickyKeys47CF20 sk;
    sk.cbSize = sizeof(sk);
    SystemParametersInfoA(0x3A, sizeof(sk), &sk, 0);    // SPI_GETSTICKYKEYS
    if (sk.dwFlags & 1)
    {
        sk.dwFlags &= ~1;
        SystemParametersInfoA(0x3B, sizeof(sk), &sk, 0);    // SPI_SETSTICKYKEYS
    }
    char path[260];
    SHGetSpecialFolderPathA(0, path, 5, 1);     // CSIDL_PERSONAL
    SetSaveRoot_4762D0(path);
    g_cfgFullscreen = true;
    g_cfgWidth = 640;
    g_cfgHeight = 480;
    g_cfgBpp = 32;
    g_cfgPosX = 0;
    g_cfgPosY = 0;
    g_noMovies = false;
    g_noShadows = false;
    ParseCommandLine_47C7F0(cmdLine);
    g_hInstance = instance;
    g_showCmd = showCmd;
    CoInitializeEx(0, 0);
    if (!CreateMainWindow_47CE70())
        return 0;
    if (!InitRenderer_4B80D0(g_windowTitle, g_80DE88))
        return 0;
    g_binkDll = LoadLibraryA("binkw32.dll");
    srand((unsigned)time(0));
    if (!GameInit_4143B0(0))
        return 0;
    Msg47CF20 msg;
    for (;;)
    {
        if (PeekMessageA(&msg, 0, 0, 0, 1))
        {
            if (msg.message == 0x12)    // WM_QUIT
                break;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        else if (g_runWhenInactive && !GameTick_4143E0())
            break;
    }
    GameShutdown_4143F0();
    Shutdown_47C700();
    return 1;
}

struct PCFile
{
    FILE* m_file;
    char m_name[0x100];
};
extern PCFile g_pcFiles[4];
struct FileInfo
{
    int m_owner;
    u8 pad4[8];
    int m_size;
    u8 pad10[4];
    int m_pos;
    s8 m_id;
    u8 pad19[3];
};
extern FileInfo g_files[4];
int FindFreeSlot_476360();

// FUNCTION: PMR 0x00475000
int OpenFile_475000(int owner, const char* name, u32 flags, int* sizeOut)
{
    bool check = true;
    char full[260];
    const char* ext = strrchr(name, '.');
    if (!(flags & 8) && ext)
    {
        const char* dir = LookupName_4769A0(ext + 1);
        if (dir)
        {
            strcpy(full, dir);
            strcat(full, "\\");
            strcat(full, name);
            name = full;
        }
    }
    int slot = FindFreeSlot_476360();
    if (slot == -1)
        return -1;
    char mode[16];
    u32 write = flags & 1;
    if (write)
    {
        check = false;
        mode[0] = ((u8)flags & 4) ? 'w' : 'a';
    }
    else
        mode[0] = 'r';
    mode[1] = (flags & 2) ? 0 : 'b';
    mode[2] = 0;
    if (check == true)
    {
        FILE* f = fopen(name, "rb");
        g_pcFiles[slot].m_file = f;
        if (!f)
            return -1;
        fclose(f);
        g_pcFiles[slot].m_file = 0;
    }
    FILE* f = fopen(name, mode);
    g_pcFiles[slot].m_file = f;
    if (f)
    {
        g_files[slot].m_id = 1;
        long pos = ftell(f);
        fseek(g_pcFiles[slot].m_file, 0, SEEK_END);
#if defined(_MSC_VER) && !defined(__clang__)
        g_files[slot].m_size = ftell(g_pcFiles[slot].m_file);
#else
        g_files[slot].m_size = (int)ftell(g_pcFiles[slot].m_file);
#endif
        fseek(g_pcFiles[slot].m_file, pos, SEEK_SET);
        if (write)
        {
            fseek(g_pcFiles[slot].m_file, 0, SEEK_END);
            g_files[slot].m_pos = g_files[slot].m_size;
        }
        else
        {
            fseek(g_pcFiles[slot].m_file, 0, SEEK_SET);
            g_files[slot].m_pos = 0;
        }
        if (sizeOut)
            *sizeOut = g_files[slot].m_size;
        strcpy(g_pcFiles[slot].m_name, name);
        return ((owner << 8) | g_files[slot].m_id) << 8 | slot;
    }
    return -1;
}

extern "C" __declspec(dllimport) u32 __stdcall GetFileAttributesA(const char* path);
extern "C" __declspec(dllimport) int __stdcall CreateDirectoryA(const char* path, void* security);

// FUNCTION: PMR 0x00475790
int OpenSave_475790(int unused, const char* name, u32 flags, int* sizeOut)
{
    char path[260];
    strcpy(path, g_aFileCreationPath);
    strcat(path, "\\");
    strcat(path, g_ProfileInfo.m_dir);
    if (GetFileAttributesA(path) == 0xFFFFFFFF && !CreateDirectoryA(path, 0))
        return -1;
    strcat(path, "\\");
    strcat(path, g_ProfileInfo.m_name);
    if (GetFileAttributesA(path) == 0xFFFFFFFF && !CreateDirectoryA(path, 0))
        return -1;
    strcpy(path, g_ProfileInfo.m_dir);
    strcat(path, "\\");
    strcat(path, g_ProfileInfo.m_name);
    strcat(path, "\\");
    strcat(path, name);
    strcat(path, ".sav");
    if (g_aFileCreationPath[0]) {
        char full[260];
        strcpy(full, g_aFileCreationPath);
        strcat(full, "\\");
        strcat(full, path);
        strcpy(path, full);
    }
    return OpenFile_475000(2, path, flags, sizeOut);
}

void ParseOption_47C5B0(const char* name, const char* value);

// FUNCTION: PMR 0x0047C7F0
void ParseCommandLine_47C7F0(const char* cmd)
{
    char value[128];
    char name[128];
    __w64 int len = strlen(cmd);
    int i = 0;
    u32 state = 0;
    int n = 0;
    if (cmd && len)
    {
        bool done = false;
        while (!done)
        {
            char c = cmd[i];
            if (i++ == len)
                break;
            switch (c)
            {
            case ' ':
                if (state == 1)
                {
                    name[n] = 0;
                    state = 2;
                    n = 0;
                }
                else if (state == 3)
                {
                    value[n] = 0;
                    state = 0;
                    ParseOption_47C5B0(name, value);
                }
                break;
            case '-':
                if (state != 0)
                {
                    if (state != 2)
                        break;
                    ParseOption_47C5B0(name, value);
                }
                state = 1;
                n = 0;
                name[0] = 0;
                value[0] = 0;
                break;
            default:
                if (state == 1)
                    name[n++] = c;
                else if (state >= 2)
                {
                    value[n++] = c;
                    state = 3;
                }
                break;
            }
        }
        if (state == 1)
        {
            name[n] = 0;
            ParseOption_47C5B0(name, value);
        }
        else if (state == 3)
        {
            value[n] = 0;
            ParseOption_47C5B0(name, value);
        }
    }
}
