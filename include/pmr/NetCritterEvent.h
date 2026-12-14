#ifndef PMR_NETCRITTEREVENT_H
#define PMR_NETCRITTEREVENT_H

#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/GhostKartData.h"
#include "pmr/MessageFormatter.h"

class Thing_Base;
class Player_Base;
class NetTypes;
struct Script_Critter;
namespace sbi { namespace net { class Message; struct ClientSet; class Engine; } }

struct NewCritterData
{
    u32 m_0;
    Thing_Base* m_master;
    u32 m_8;
    u32 m_C;
    Vector m_pos;
    Quaternion m_rot;
    Quaternion m_spin;
    Script_Critter* m_script;
    Player_Base* m_parent;
    u8 m_remote;
};

struct NetVector3
{
    float x, y, z;
    operator Vector() const;
};
struct NetVector16
{
    operator Vector() const;
    bool operator!=(const NetVector16& o) const;
    s16 x, y, z;
};

struct NetCritterData
{
    static NetCritterData Default();
    static int Register(NetTypes* types, sbi::net::Engine* engine);
    int m_key;
    u32 m_time;
    GhostKartRotation m_rot;
    NetVector24 m_pos;
    NetVector16 m_vel;
};

struct NetScriptRef
{
    u8 m_pack;
    u8 m_file;
    u32 m_index;
    void Write(char*& p, sbi::net::MessageFormatter* f) const
    {
        f->Write(m_pack, p);
        f->Write(m_file, p);
        f->Write(m_index, p);
    }
    void Read(sbi::net::MessageReader* r, sbi::net::MessageFormatter* f)
    {
        f->Read(r, m_pack);
        f->Read(r, m_file);
        f->Read(r, m_index);
    }
};

namespace NetCritterEvent {
enum Type { CREATE, CREATE_SLAVE, STATE, RELEASE };
// The head of CreateData (Create builds it first).
struct CreateHead
{
    CreateHead() {}
    CreateHead(int type, u32 v) : m_type(type), m_4(v) {}
    int m_type;
    u32 m_4;
};
// A created critter (CREATE / CREATE_SLAVE).
struct CreateData
{
    int m_type;
    u32 m_4;
    NetVector3 m_pos;
    GhostKartRotation m_rot;
    NetScriptRef m_script;
    int m_parent;
    void Set(const CreateHead& head, const Vector& pos, const Quaternion& rot, const NetScriptRef& script, int parent);
    void Write(char*& p, sbi::net::MessageFormatter* f) const;
    void Read(sbi::net::MessageReader* r, sbi::net::MessageFormatter* f);
};
// A slave's place on its master (CREATE_SLAVE).
struct SlaveData
{
    int m_master;
    s16 m_list;
    u16 m_slaveType;
    u8 m_node;
    void Write(char*& p, sbi::net::MessageFormatter* f) const;
    void Read(sbi::net::MessageReader* r, sbi::net::MessageFormatter* f);
};
// A state change (STATE).
struct StateData
{
    u8 m_state;
    u8 m_flags;
    int m_target;
    NetScriptRef m_script;
    int m_10;
    u16 m_14;
    void Write(char*& p, sbi::net::MessageFormatter* f) const;
    void Read(sbi::net::MessageReader* r, sbi::net::MessageFormatter* f);
    bool operator==(const StateData& o) const;
};
struct Event
{
    u8 m_type;
    int m_key;
    union
    {
        CreateData m_create;
        StateData m_state;
    };
    SlaveData m_slave;
    void Send(sbi::net::Message* message, sbi::net::ClientSet to);
    void Receive(sbi::net::MessageReader* reader);
};
}

#endif
