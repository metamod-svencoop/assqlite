#pragma once

#include <cstddef>
#include <string>

#include "CASBaseObject.h"

class CASSQLItem : public CASBaseGCObject
{
public:
    CASSQLItem();
    ~CASSQLItem() override;

    static CASSQLItem* Factory();
    static CASSQLItem* ParamFactory(const char* str);
    static CASSQLItem* ParamFactory(const char* data, size_t len);

    // AngelScript API
    void   Get(CString* str);
    int64  GetInt64();
    int32  GetInt();
    uint64 GetUInt64();
    uint32 GetUInt();
    double GetReal();
    void*  GetBlob();
    bool   IsNull();

private:
    void SetData(const char* data, size_t len);

    std::string m_szData;
    bool        m_bIsNull = true;
};
