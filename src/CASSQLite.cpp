#include "CASSQLite.h"

#include <cstring>
#include <filesystem>

#include <extdll.h>
#include <meta_api.h>
#include <sqlite3.h>

#include "CASSQLItem.h"

namespace
{
constexpr int kSQLiteClosed = 999;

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

CASModule* GetCurrentModule()
{
    if (ASEXT_GetCurrentModule)
    {
        if (auto* mod = ASEXT_GetCurrentModule())
            return mod;
    }
    auto* manager = ASEXT_GetServerManager ? ASEXT_GetServerManager() : nullptr;
    return manager ? manager->curModule : nullptr;
}

bool ResolveStorePath(const std::string& rawPath, std::string& outResolved)
{
    namespace fs = std::filesystem;
    if (rawPath.empty())
        return false;

    std::error_code ec;
    const fs::path  storeRoot = fs::weakly_canonical(fs::path("svencoop/scripts/plugins/store"), ec);
    if (ec || storeRoot.empty())
        return false;

    const fs::path candidate = fs::weakly_canonical(storeRoot / fs::path(rawPath), ec);
    if (ec || candidate.empty())
        return false;

    auto rootIt = storeRoot.begin();
    auto candIt = candidate.begin();
    for (; rootIt != storeRoot.end(); ++rootIt, ++candIt)
    {
        if (candIt == candidate.end() || *candIt != *rootIt)
            return false;
    }
    if (candIt == candidate.end())
        return false;

    const fs::path parent = candidate.parent_path();
    if (!parent.empty() && !fs::exists(parent, ec))
    {
        fs::create_directories(parent, ec);
        if (ec)
            return false;
    }

    outResolved = candidate.string();
    return true;
}
} // namespace

CASSQLite::CASSQLite(CString* szPath, int iMode) :
    m_iMode(iMode)
{
    bool pathValid = false;
    if (szPath)
    {
        const std::string rawPath = szPath->c_str();
        // URI and in-memory modes bypass filesystem store sandbox.
        if (rawPath != ":memory:" && (iMode & SQLITE_OPEN_URI) == 0 && (iMode & SQLITE_OPEN_MEMORY) == 0)
        {
            pathValid = ResolveStorePath(rawPath, m_szStoredPath);
        }
        else
        {
            m_szStoredPath = rawPath;
            pathValid      = !m_szStoredPath.empty();
        }
    }

    if (pathValid)
    {
        const int rc = sqlite3_open_v2(m_szStoredPath.c_str(), &m_pDatabase, m_iMode, nullptr);
        if (rc == SQLITE_OK && m_pDatabase != nullptr)
        {
            m_bAvailable = true;
            m_bClosed    = false;
        }
        else
        {
            if (m_pDatabase)
            {
                sqlite3_close(m_pDatabase);
                m_pDatabase = nullptr;
            }
            m_bAvailable = false;
            m_bClosed    = true;
        }
    }
    else
    {
        m_pDatabase  = nullptr;
        m_bAvailable = false;
        m_bClosed    = false;
    }

    asIScriptEngine* engine = GetScriptEngine();
    if (engine)
        m_pItemInfo = engine->GetTypeInfoByName("CSQLite");
}

CASSQLite::~CASSQLite()
{
    Close();
}

CASSQLite* CASSQLite::Factory(CString* szPath, int iMode)
{
    CASSQLite* obj = new CASSQLite(szPath, iMode);
    if (auto* engine = GetScriptEngine())
    {
        if (obj->m_pItemInfo)
            engine->NotifyGarbageCollectorOfNewObject(obj, obj->m_pItemInfo);
    }
    return obj;
}

int CASSQLite::Call(CString* sql, fnSqlCallBack callback, aslScriptFunction* pfnASCallBack, void* any, CString* errMsg)
{
    if (m_bClosed)
        return kSQLiteClosed;
    if (!m_bAvailable || !m_pDatabase || !sql)
        return SQLITE_ERROR;

    int   iReturn = SQLITE_OK;
    char* zErrMsg = nullptr;
    if (callback && pfnASCallBack)
    {
        void* param[2] = {pfnASCallBack, any};
        iReturn        = sqlite3_exec(m_pDatabase, sql->c_str(), callback, param, &zErrMsg);
    }
    else
    {
        iReturn = sqlite3_exec(m_pDatabase, sql->c_str(), nullptr, nullptr, &zErrMsg);
    }

    if (zErrMsg)
    {
        if (errMsg)
            errMsg->assign(zErrMsg, std::strlen(zErrMsg));
        sqlite3_free(zErrMsg);
    }
    return iReturn;
}

int CASSQLite::Open()
{
    if (!m_bClosed || m_szStoredPath.empty())
        return SQLITE_ERROR;

    const int rc = sqlite3_open_v2(m_szStoredPath.c_str(), &m_pDatabase, m_iMode, nullptr);
    if (rc == SQLITE_OK && m_pDatabase != nullptr)
    {
        m_bClosed    = false;
        m_bAvailable = true;
    }
    else if (m_pDatabase)
    {
        sqlite3_close(m_pDatabase);
        m_pDatabase = nullptr;
    }
    return rc;
}

int CASSQLite::ExecSync(CString* sql, CASSQLGrid** gridOut, CString* errMsg)
{
    if (m_bClosed)
        return kSQLiteClosed;
    if (!m_bAvailable || !m_pDatabase || !sql)
        return SQLITE_ERROR;

    char*  zErrMsg = nullptr;
    char** pResult = nullptr;
    int    nRow    = 0;
    int    nColumn = 0;
    int    iReturn = sqlite3_get_table(m_pDatabase, sql->c_str(), &pResult, &nRow, &nColumn, &zErrMsg);
    if (iReturn != SQLITE_OK)
    {
        if (zErrMsg)
        {
            if (errMsg)
                errMsg->assign(zErrMsg, std::strlen(zErrMsg));
            sqlite3_free(zErrMsg);
        }
        if (pResult)
            sqlite3_free_table(pResult);
        return iReturn;
    }

    const size_t gridRows = nColumn > 0 ? static_cast<size_t>(nRow) + 1 : 0;
    const size_t gridCols = nColumn > 0 ? static_cast<size_t>(nColumn) : 0;
    CASSQLGrid*  grid     = CASSQLGrid::Factory(gridRows, gridCols);
    for (size_t i = 0; i < gridRows; i++)
    {
        for (size_t j = 0; j < gridCols; j++)
        {
            char*       res = pResult[i * gridCols + j];
            CASSQLItem* val = res == nullptr ? CASSQLItem::Factory() : CASSQLItem::ParamFactory(res);
            grid->Set(i, j, val);
        }
    }

    if (gridOut)
    {
        if (*gridOut != nullptr)
            (*gridOut)->Release();
        *gridOut = grid;
    }
    else
    {
        grid->Release();
    }

    if (zErrMsg)
    {
        if (errMsg)
            errMsg->assign(zErrMsg, std::strlen(zErrMsg));
        sqlite3_free(zErrMsg);
    }
    if (pResult)
        sqlite3_free_table(pResult);
    return iReturn;
}

int CASSQLite::Exec(CString* sql, CString* errMsg)
{
    return Call(sql, nullptr, nullptr, nullptr, errMsg);
}

int CASSQLite::ExecWithCallBack(CString* sql, aslScriptFunction* pfnASCallBack, void* any, CString* errMsg)
{
    return Call(sql, &Sqlite3Callback, pfnASCallBack, any, errMsg);
}

void CASSQLite::Close()
{
    if (m_pDatabase)
    {
        sqlite3_close(m_pDatabase);
        m_pDatabase = nullptr;
    }
    m_bClosed    = true;
    m_bAvailable = false;
}

int CASSQLite::Sqlite3Callback(void* param, int column_size, char* column_value[], char* column_name[])
{
    asIScriptEngine* engine = GetScriptEngine();
    if (!engine)
        return 0;

    asITypeInfo*       aryInfo       = engine->GetTypeInfoByDecl("array<CSQLItem@>");
    asIScriptFunction* funcAryInsert = aryInfo ? aryInfo->GetMethodByName("insertLast") : nullptr;
    if (!aryInfo || !funcAryInsert)
        return 0;

    asIScriptContext* ctx     = engine->RequestContext();
    void*             aryVal  = engine->CreateScriptObject(aryInfo);
    void*             aryName = engine->CreateScriptObject(aryInfo);
    for (int i = 0; i < column_size; i++)
    {
        ctx->Prepare(funcAryInsert);
        ctx->SetObject(aryVal);
        char*       res = column_value[i];
        CASSQLItem* val = res == nullptr ? CASSQLItem::Factory() : CASSQLItem::ParamFactory(res);
        ctx->SetArgObject(0, &val);
        ctx->Execute();
        val->Release();

        ctx->Prepare(funcAryInsert);
        ctx->SetObject(aryName);
        res              = column_name[i];
        CASSQLItem* name = res == nullptr ? CASSQLItem::Factory() : CASSQLItem::ParamFactory(res);
        ctx->SetArgObject(0, &name);
        ctx->Execute();
        name->Release();
    }
    engine->ReturnContext(ctx);

    void**             paramArray    = static_cast<void**>(param);
    aslScriptFunction* pfnASCallBack = static_cast<aslScriptFunction*>(paramArray[0]);
    void*              callbackParam = paramArray[1];
    CASFunction*       pCallback     = ASEXT_CreateCASFunction(pfnASCallBack, GetCurrentModule(), 1);
    if (pCallback != nullptr)
    {
        (*ASEXT_CallCASBaseCallable)(pCallback, 0, callbackParam, column_size, aryVal, aryName);
        ASEXT_DereferenceCASFunction(pCallback);
    }

    engine->ReleaseScriptObject(aryVal, aryInfo);
    engine->ReleaseScriptObject(aryName, aryInfo);
    return 0;
}
