#include "CASSQLItem.h"

#include <cstdlib>
#include <cstring>

namespace
{
asIScriptEngine* GetScriptEngine()
{
    if (ASEXT_GetScriptEngine)
    {
        if (auto* engine = ASEXT_GetScriptEngine())
            return engine;
    }
    auto* manager = ASEXT_GetServerManager ? ASEXT_GetServerManager() : nullptr;
    return manager ? manager->scriptEngine : nullptr;
}
} // namespace

CASSQLItem::CASSQLItem() :
    m_bIsNull(true)
{
}

CASSQLItem::~CASSQLItem()
{
    m_szData.clear();
}

CASSQLItem* CASSQLItem::Factory()
{
    CASSQLItem*      obj    = new CASSQLItem();
    asIScriptEngine* engine = GetScriptEngine();
    if (engine)
    {
        asITypeInfo* type = engine->GetTypeInfoByName("CSQLItem");
        if (type)
            engine->NotifyGarbageCollectorOfNewObject(obj, type);
    }
    return obj;
}

CASSQLItem* CASSQLItem::ParamFactory(const char* str)
{
    if (!str)
        return Factory();
    return ParamFactory(str, std::strlen(str));
}

CASSQLItem* CASSQLItem::ParamFactory(const char* data, size_t len)
{
    CASSQLItem* pItem = Factory();
    if (data)
        pItem->SetData(data, len);
    return pItem;
}

void CASSQLItem::SetData(const char* data, size_t len)
{
    m_szData.assign(data, len);
    m_bIsNull = false;
}

void CASSQLItem::Get(CString* str)
{
    if (!str)
        return;
    if (m_bIsNull)
        str->assign("", 0);
    else
        str->assign(m_szData.c_str(), m_szData.size());
}

int64 CASSQLItem::GetInt64()
{
    return m_bIsNull ? 0 : std::atoll(m_szData.c_str());
}

int32 CASSQLItem::GetInt()
{
    return m_bIsNull ? 0 : std::atoi(m_szData.c_str());
}

uint64 CASSQLItem::GetUInt64()
{
    return m_bIsNull ? 0 : std::strtoull(m_szData.c_str(), nullptr, 10);
}

uint32 CASSQLItem::GetUInt()
{
    return m_bIsNull ? 0u : static_cast<uint32>(std::strtoul(m_szData.c_str(), nullptr, 10));
}

double CASSQLItem::GetReal()
{
    return m_bIsNull ? 0.0 : std::atof(m_szData.c_str());
}

void* CASSQLItem::GetBlob()
{
    if (m_bIsNull)
        return nullptr;

    asIScriptEngine* engine = GetScriptEngine();
    if (!engine)
        return nullptr;

    asITypeInfo* aryInfo = engine->GetTypeInfoByDecl("array<uint8>");
    if (!aryInfo)
        return nullptr;

    void* ary = engine->CreateScriptObject(aryInfo);
    if (!ary)
        return nullptr;

    if (!m_szData.empty())
    {
        asIScriptFunction* funcResize = aryInfo->GetMethodByDecl("void resize(uint)");
        asIScriptFunction* funcIndex  = aryInfo->GetMethodByDecl("uint8& opIndex(uint)");
        asIScriptContext*  ctx        = engine->RequestContext();
        if (ctx && funcResize && funcIndex)
        {
            const asUINT len = static_cast<asUINT>(m_szData.size());
            ctx->Prepare(funcResize);
            ctx->SetObject(ary);
            ctx->SetArgDWord(0, len);
            if (ctx->Execute() == asEXECUTION_FINISHED)
            {
                ctx->Prepare(funcIndex);
                ctx->SetObject(ary);
                ctx->SetArgDWord(0, 0);
                if (ctx->Execute() == asEXECUTION_FINISHED)
                {
                    void* dst = ctx->GetReturnAddress();
                    if (dst)
                        std::memcpy(dst, m_szData.data(), m_szData.size());
                }
            }
        }
        if (ctx)
            engine->ReturnContext(ctx);
    }

    return ary;
}

bool CASSQLItem::IsNull()
{
    return m_bIsNull;
}
