#include "CASBaseObject.h"

void CASBaseRefObject::AddRef()
{
    m_RefCount++;
}

void CASBaseRefObject::Release()
{
    if (--m_RefCount == 0)
        delete this;
}

void CASBaseGCObject::AddRef()
{
    m_RefCount = (m_RefCount & 0x7FFFFFFFu) + 1;
}

void CASBaseGCObject::Release()
{
    m_RefCount &= 0x7FFFFFFFu;
    if (--m_RefCount == 0)
        delete this;
}

void CASBaseGCObject::SetGCFlag()
{
    m_RefCount |= 0x80000000u;
}

bool CASBaseGCObject::GetGCFlag()
{
    return (m_RefCount & 0x80000000u) != 0;
}

int CASBaseGCObject::GetRefCount()
{
    return static_cast<int>(m_RefCount & 0x7FFFFFFFu);
}

void CASBaseGCObject::EnumReferences(asIScriptEngine* /*engine*/)
{
}

void CASBaseGCObject::ReleaseReferences(asIScriptEngine* /*engine*/)
{
}
