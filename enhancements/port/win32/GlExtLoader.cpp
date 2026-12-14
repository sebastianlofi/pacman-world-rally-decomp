// Our replacement for the ATI GL extension loader that PMR.exe links (third-party code at 0x004EEA50 -
// 0x004F365E: `InitSoftwareShaders` 0x004F3650 and the procedure pointers it fills, 0x008693E8 -
// 0x00869548). The enhanced clang-cl Windows x86 build (winlink.py) links this file
// instead of those bytes.
//
// The game calls InitSoftwareShaders only when the driver has no GL_NV_vertex_program
// (GLCaps4B8200::Probe, decomp big34/gs_big34.cpp) and then uses the EXT_vertex_shader path
// (ShaderManager_GL_EXT, the shadow-volume extrusion) when g_8694CC is set. Names and types are the
// decomp's (ShaderManager_GL_EXT.cpp, gs_big34.cpp), so the objects link by name.

extern "C" __declspec(dllimport) void* __stdcall wglGetProcAddress(const char* name);
extern "C" __declspec(dllimport) const unsigned char* __stdcall glGetString(unsigned name);

void (__stdcall* g_8693E8)(unsigned, int, int);                          // glDrawArraysEXT
void (__stdcall* g_8693EC)(int, unsigned, int, int, const void*);        // glVertexPointerEXT
void (__stdcall* g_8693F0)(unsigned, int, int, const void*);             // glNormalPointerEXT
unsigned char g_8694CC;                                                  // GL_EXT_vertex_shader usable
void (__stdcall* g_8694D0)();                                            // glBeginVertexShaderEXT
void (__stdcall* g_8694D4)();                                            // glEndVertexShaderEXT
void (__stdcall* g_8694D8)(unsigned);                                    // glBindVertexShaderEXT
unsigned (__stdcall* g_8694DC)(unsigned);                                // glGenVertexShadersEXT
void (__stdcall* g_8694E4)(unsigned, unsigned, unsigned);                // glShaderOp1EXT
void (__stdcall* g_8694E8)(unsigned, unsigned, unsigned, unsigned);      // glShaderOp2EXT
void (__stdcall* g_8694F0)(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);   // glSwizzleEXT
unsigned (__stdcall* g_869500)(unsigned, unsigned, unsigned, unsigned);  // glGenSymbolsEXT
void (__stdcall* g_869504)(unsigned, unsigned, const void*);             // glSetInvariantEXT
void (__stdcall* g_869508)(unsigned, unsigned, const void*);             // glSetLocalConstantEXT
unsigned (__stdcall* g_869548)(unsigned);                                // glBindParameterEXT

namespace {

bool HasExtension(const char* list, const char* name)
{
    if (!list)
        return false;
    int n = 0;
    while (name[n])
        ++n;
    for (const char* p = list; *p;) {
        while (*p == ' ')
            ++p;
        int len = 0;
        while (p[len] && p[len] != ' ')
            ++len;
        if (len == n) {
            int i = 0;
            while (i < n && p[i] == name[i])
                ++i;
            if (i == n)
                return true;
        }
        p += len;
    }
    return false;
}

template <class T>
bool Load(T& slot, const char* name)
{
    slot = reinterpret_cast<T>(wglGetProcAddress(name));
    return slot != 0;
}

} // namespace

void InitSoftwareShaders()
{
    const char* ext = reinterpret_cast<const char*>(glGetString(0x1F03));   // GL_EXTENSIONS
    bool ok = HasExtension(ext, "GL_EXT_vertex_array");
    ok = Load(g_8693E8, "glDrawArraysEXT") && ok;
    ok = Load(g_8693EC, "glVertexPointerEXT") && ok;
    ok = Load(g_8693F0, "glNormalPointerEXT") && ok;
    bool vs = ok && HasExtension(ext, "GL_EXT_vertex_shader");
    vs = Load(g_8694D0, "glBeginVertexShaderEXT") && vs;
    vs = Load(g_8694D4, "glEndVertexShaderEXT") && vs;
    vs = Load(g_8694D8, "glBindVertexShaderEXT") && vs;
    vs = Load(g_8694DC, "glGenVertexShadersEXT") && vs;
    vs = Load(g_8694E4, "glShaderOp1EXT") && vs;
    vs = Load(g_8694E8, "glShaderOp2EXT") && vs;
    vs = Load(g_8694F0, "glSwizzleEXT") && vs;
    vs = Load(g_869500, "glGenSymbolsEXT") && vs;
    vs = Load(g_869504, "glSetInvariantEXT") && vs;
    vs = Load(g_869508, "glSetLocalConstantEXT") && vs;
    vs = Load(g_869548, "glBindParameterEXT") && vs;
    g_8694CC = vs ? 1 : 0;
}
