#include "pmr/types.h"
#include "pmr/ViewSize.h"
struct C4365B0_H { __w64 unsigned int v; };
struct C4365B0_Obj
{
    u32 m_0;
    u16 m_4;
    u16 m_6;
    C4365B0_H m_8;
    u8 padc[PMR_VIEW_SIZE(0x34, 0x38)];
    u32 m_40;
    u8 pad44[PMR_VIEW_SIZE(0xC, 0x14)];
};
struct C4365B0_Key { C4365B0_Obj* m_0; u32 m_4; u8 m_8; };
struct C4365B0_Link { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x38)]; C4365B0_Link* m_1c; u8 pad20[PMR_VIEW_SIZE(0x24, 0x28)]; C4365B0_H m_44; u8 pad48[4]; u32 m_4c; C4365B0_H Handle() const { return m_44; } };
struct C4365B0_Links { u8 pad0[PMR_VIEW_SIZE(0x2C, 0x40)]; C4365B0_Link* m_2c; };
class World_Process { public: u32 GetTilesOfType(u32 type, void* data, u32 size, u32* stride); };
struct C4365B0_Owner { u8 pad0[PMR_VIEW_SIZE(0xBC, 0xE0)]; C4365B0_Links* m_bc; u8 padc0[PMR_VIEW_SIZE(0x28, 0x50)]; World_Process* m_e8; };
class ActionManager_Process
{
public:
    u8 pad0[PMR_ACTMGR_20];
    C4365B0_Owner* m_20;
    C4365B0_Obj* GetSelectedTACTile(C4365B0_Key* key, u32* iter, C4365B0_Obj* filter);
};
// FUNCTION: PMR 0x004365B0 // PSP: ActionManager_Process::GetSelectedTACTile(TACScript_A_SelectTile*, unsigned int*, WGX_TileBase*)
C4365B0_Obj* ActionManager_Process::GetSelectedTACTile(C4365B0_Key* key, u32* iter, C4365B0_Obj* filter)
{
    if (key)
    {
        bool byId = false;
        bool exact = false;
        u32 id = 0;
        switch (key->m_8)
        {
        case 1:
            if (*iter > 0)
                return 0;
            exact = true;
            if (key->m_4 != 0xB)
            {
                *iter = 1;
                return key->m_0;
            }
        case 2:
            byId = !exact;
#if defined(_MSC_VER)
            id = (u32)key->m_0;
#else
            id = (u32)(uptr)key->m_0;
#endif
        case 4:
        {
            u32 n;
            if (key->m_4 != 0xB)
            {
                if (m_20 && m_20->m_e8)
                {
                    World_Process* t = m_20->m_e8;
                    u8* data;
                    u32 stride;
                    n = t->GetTilesOfType(key->m_4, &data, 0, &stride);
                    if (n > 0)
                    {
                        data += *iter * stride;
                        while (*iter < n)
                        {
                            (*iter)++;
                            C4365B0_Obj* e = (C4365B0_Obj*)data;
                            data += stride;
                            if (!byId)
                                return e;
                            if (e->m_6 == id)
                                return e;
                        }
                    }
                }
            }
            else
            {
                if (m_20 && m_20->m_e8)
                {
                    World_Process* t = m_20->m_e8;
                    C4365B0_Obj* data;
                    n = t->GetTilesOfType(0xB, &data, 0x50, 0);
                    if (n > 0)
                    {
                        C4365B0_Obj* e;
                        while (*iter < n)
                        {
                            e = &data[(*iter)++];
                            if ((!exact || e == key->m_0) && (!byId || e->m_6 == id) && e)
                            {
                                if (!m_20)
                                    return e;
                                C4365B0_Links* ls = m_20->m_bc;
                                if (!ls)
                                    return e;
                                if (e->m_4 != 0xB)
                                    return e;
                                C4365B0_Link* l = ls->m_2c;
                                if (!l)
                                    return e;
                                do
                                {
                                    if (l->m_4c == e->m_40)
                                    {
                                        e->m_8 = l->Handle();
                                        return e;
                                    }
                                    l = l->m_1c;
                                } while (l);
                                return e;
                            }
                        }
                    }
                }
            }
            return 0;
        }
        case 5:
            if (*iter > 0)
                return 0;
            *iter = 1;
            if (!filter || filter->m_4 == key->m_4)
                return filter;
            return 0;
        }
    }
    return 0;
}

#if !defined(_MSC_VER)
static_assert(sizeof(C4365B0_Obj) == 0x60 && __builtin_offsetof(C4365B0_Obj, m_40) == 0x48 &&
              __builtin_offsetof(C4365B0_Link, m_44) == PMR_PLAYER_THING && __builtin_offsetof(C4365B0_Link, m_4c) == PMR_PLAYER_NUM,
              "GetSelectedTACTile's views (WGX_TilePlayer, Player_Base) natively");
#endif
