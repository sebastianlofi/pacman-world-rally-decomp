#include "pmr/types.h"

class IType
{
public:
    virtual bool IsOfType(unsigned int type) = 0;
    virtual unsigned int GetTypeID() = 0;
    IType* GetObjectIfOfType(unsigned int type);
};

class TypeRegistrationObject
{
public:
    unsigned int m_id;
    int m_hash;
    TypeRegistrationObject(unsigned int type, char* name);
};

// GLOBAL: PMR 0x0081CDA8
int s_IDRegistrationArray[3];

// FUNCTION: PMR 0x004A1CE0 // PSP: HashString(char*)
int HashString(char* s)
{
    int h = 0;
    while (*s)
        h = h * 31 + *s++;
    return h;
}

// FUNCTION: PMR 0x004A1D10 // PSP: TypeRegistrationObject::TypeRegistrationObject(unsigned int, char*)
TypeRegistrationObject::TypeRegistrationObject(unsigned int type, char* name)
{
    m_id = s_IDRegistrationArray[type]++;
    m_hash = HashString(name);
}

// FUNCTION: PMR 0x004A1D60 // PSP: IType::GetObjectIfOfType(unsigned int)
IType* IType::GetObjectIfOfType(unsigned int type)
{
    return IsOfType(type) ? this : 0;
}
