#ifndef PMR_TYPEREGISTRATIONOBJECT_H
#define PMR_TYPEREGISTRATIONOBJECT_H

class TypeRegistrationObject
{
public:
    unsigned int m_id;
    int m_hash;
    TypeRegistrationObject(unsigned int type, char* name);
};

#endif
