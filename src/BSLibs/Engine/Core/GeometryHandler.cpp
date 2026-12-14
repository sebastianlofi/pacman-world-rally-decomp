#include "pmr/types.h"
#include "pmr/Memory.h"
#include <string.h>
#line 5 "C:\\Projects_PMR\\BSLibs\\Engine\\Core\\GeometryHandler.cpp"

void* operator new(size_t size, const char* file, int line);
struct Geom4A0BC0 { void* m_0; char m_name[0x48]; s16 m_4c; u16 m_4e; };
extern "C" int __cdecl _stricmp(const char* a, const char* b);
struct GeometryHandlerData { Geom4A0BC0* m_entries; u32 m_used; u32 m_size; };
// GLOBAL: PMR 0x0081CD9C
GeometryHandlerData g_GeometryHandler;
// FUNCTION: PMR 0x004A0BC0 // PSP: GeometryHandler_Create
bool GeometryHandler_Create(u32 n)
{
    g_GeometryHandler.m_entries = (Geom4A0BC0*)operator new(n * sizeof(Geom4A0BC0), __FILE__, 0x45);
    if (!g_GeometryHandler.m_entries)
        return false;
    g_GeometryHandler.m_size = n;
    g_GeometryHandler.m_used = 0;
    for (u32 i = 0; i < g_GeometryHandler.m_size; i++) {
        g_GeometryHandler.m_entries[i].m_0 = 0;
        g_GeometryHandler.m_entries[i].m_4c = 0;
    }
    return true;
}

// FUNCTION: PMR 0x004A0C40 // PSP: GeometryHandler_FreeGeometry
void GeometryHandler_FreeGeometry(void* data, bool force)
{
    if (!data)
        return;
    for (u32 i = 0; i < g_GeometryHandler.m_size; i++) {
        if (g_GeometryHandler.m_entries[i].m_0 == data) {
            if (--g_GeometryHandler.m_entries[i].m_4c, force || g_GeometryHandler.m_entries[i].m_4c < 1) {
                operator delete[](data);
                g_GeometryHandler.m_entries[i].m_0 = 0;
                g_GeometryHandler.m_entries[i].m_name[0] = 0;
                g_GeometryHandler.m_used--;
            }
        }
    }
}

// FUNCTION: PMR 0x004A0CC0 // PSP: GeometryHandler_RemoveNoDelete
void GeometryHandler_RemoveNoDelete(void* data, const char* name)
{
    if (!data || !name)
        return;
    for (u32 i = 0; i < g_GeometryHandler.m_size; i++) {
        if (g_GeometryHandler.m_entries[i].m_0 == data && _stricmp(g_GeometryHandler.m_entries[i].m_name, name) == 0) {
            g_GeometryHandler.m_entries[i].m_4c = 0;
            g_GeometryHandler.m_entries[i].m_0 = 0;
            g_GeometryHandler.m_entries[i].m_name[0] = 0;
            g_GeometryHandler.m_used--;
        }
    }
}

// FUNCTION: PMR 0x004A0D40 // PSP: GeometryHandler_ReplaceGeometry
void GeometryHandler_ReplaceGeometry(void* oldData, void* newData, const char* fileName)
{
    if (!g_GeometryHandler.m_entries || !fileName)
        return;
    char name[256];
    strcpy(name, fileName);
    char* ext = strrchr(name, '.');
    if (!ext || ext[1] != 'g')
        return;
    *ext = 0;
    for (u32 i = 0; i < g_GeometryHandler.m_size; i++) {
        if (g_GeometryHandler.m_entries[i].m_0 == oldData && _stricmp(g_GeometryHandler.m_entries[i].m_name, name) == 0) {
            operator delete[](g_GeometryHandler.m_entries[i].m_0);
            g_GeometryHandler.m_entries[i].m_0 = newData;
        }
    }
}

// FUNCTION: PMR 0x004A0E20 // PSP: GeometryHandler_AddReference
void GeometryHandler_AddReference(void* data)
{
    if (!data)
        return;
    for (u32 i = 0; i < g_GeometryHandler.m_size; i++) {
        if (g_GeometryHandler.m_entries[i].m_0 == data)
            ++g_GeometryHandler.m_entries[i].m_4c;
    }
}

// FUNCTION: PMR 0x004A0E70 // PSP: GeometryHandler_Init
void GeometryHandler_Init(u8 mode)
{
    for (u32 i = 0; i < g_GeometryHandler.m_size; i++) {
        if (mode == 1)
            g_GeometryHandler.m_entries[i].m_4c = 0;
        GeometryHandler_FreeGeometry(g_GeometryHandler.m_entries[i].m_0, 0);
    }
}

// FUNCTION: PMR 0x004A0EC0 // PSP: GeometryHandler_Destroy
void GeometryHandler_Destroy()
{
    GeometryHandler_Init(1);
    operator delete[](g_GeometryHandler.m_entries);
    g_GeometryHandler.m_entries = 0;
}
