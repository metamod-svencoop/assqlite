#pragma once

#include <extdll.h>
#include <cstdint>

#include <signatures_template.h>
#include <asext_api.h>
#include <angelscript.h>

class CASBaseRefObject
{
public:
    virtual ~CASBaseRefObject() = default;
    virtual void AddRef();
    virtual void Release();

protected:
    uint32_t m_RefCount = 1;
};

class CASBaseGCObject : public CASBaseRefObject
{
public:
    void         AddRef() override;
    void         Release() override;
    virtual void SetGCFlag();
    virtual bool GetGCFlag();
    virtual int  GetRefCount();
    virtual void EnumReferences(asIScriptEngine* engine);
    virtual void ReleaseReferences(asIScriptEngine* engine);
};
