#include <extdll.h>
#include <meta_api.h>

#include <signatures_template.h>
#include <asext_api.h>
#include <cstdlib>
#include <cstring>

#include "assqlite.h"

mBOOL dlclose_handle_invalid;

IMPORT_ASEXT_API_DEFINE();

static META_FUNCTIONS gMetaFunctionTable = {
    NULL,               // pfnGetEntityAPI
    NULL,               // pfnGetEntityAPI_Post
    GetEntityAPI2,      // pfnGetEntityAPI2
    GetEntityAPI2_Post, // pfnGetEntityAPI2_Post
    NULL,               // pfnGetNewDLLFunctions
    NULL,               // pfnGetNewDLLFunctions_Post
    NULL,               // pfnGetEngineFunctions
    NULL,               // pfnGetEngineFunctions_Post
};

plugin_info_t Plugin_info = {
    META_INTERFACE_VERSION,                         // ifvers
    "AngelScriptSQLite",                            // name
    "1.0",                                          // version
    "2026",                                         // date
    "hzqst",                                        // author
    "https://github.com/metamod-svencoop/assqlite", // url
    "ASSQLITE",                                     // logtag
    PT_ANYTIME,                                     // loadable
    PT_NEVER,                                       // unloadable
};

meta_globals_t*  gpMetaGlobals;
gamedll_funcs_t* gpGamedllFuncs;
mutil_funcs_t*   gpMetaUtilFuncs;

static bool ParseInterfaceVersion(const char* interfaceVersion, int* pMajorVersion, int* pMinorVersion)
{
    char* endPtr = nullptr;

    *pMajorVersion = static_cast<int>(strtol(interfaceVersion, &endPtr, 10));

    if (endPtr == interfaceVersion || (*endPtr != '\0' && *endPtr != ':'))
    {
        return false;
    }

    if (*endPtr == ':')
    {
        *pMinorVersion = static_cast<int>(strtol(endPtr + 1, &endPtr, 10));
        if (endPtr == interfaceVersion + 1 || *endPtr != '\0')
        {
            return false;
        }
    }
    else
    {
        *pMinorVersion = 0;
    }

    return true;
}

C_DLLEXPORT int Meta_Query(const char* interfaceVersion, plugin_info_t** pPlugInfo, mutil_funcs_t* pMetaUtilFuncs)
{
    int iMajorVersion = 0, iMinorVersion = 0;
    if (!ParseInterfaceVersion(interfaceVersion, &iMajorVersion, &iMinorVersion))
    {
        pMetaUtilFuncs->pfnLogError(PLID, "Meta_Query failed to parse version string \"%s\"!", interfaceVersion);
        return FALSE;
    }

    if (iMajorVersion < 5 || (iMajorVersion == 5 && iMinorVersion < 18))
    {
        pMetaUtilFuncs->pfnLogError(PLID, "Meta_Query version too low! expect \"%s\" but got \"%s\"", "5:18", interfaceVersion);
        return FALSE;
    }

    *pPlugInfo      = &Plugin_info;
    gpMetaUtilFuncs = pMetaUtilFuncs;
    return TRUE;
}

C_DLLEXPORT int Meta_Attach(PLUG_LOADTIME /*now*/,
                            META_FUNCTIONS*  pFunctionTable,
                            meta_globals_t*  pMGlobals,
                            gamedll_funcs_t* pGamedllFuncs)
{
    if (!pMGlobals)
    {
        LOG_ERROR(PLID, "Meta_Attach called with null pMGlobals");
        return FALSE;
    }

    gpMetaGlobals = pMGlobals;

    if (!pFunctionTable)
    {
        LOG_ERROR(PLID, "Meta_Attach called with null pFunctionTable");
        return FALSE;
    }

    memcpy(pFunctionTable, &gMetaFunctionTable, sizeof(META_FUNCTIONS));

    gpGamedllFuncs = pGamedllFuncs;

    void* asextHandle = NULL;
#ifdef _WIN32
    LOAD_PLUGIN(PLID, "addons/metamod/dlls/asext.dll", PLUG_LOADTIME::PT_ANYTIME, &asextHandle);
#else
    LOAD_PLUGIN(PLID, "addons/metamod/dlls/asext.so", PLUG_LOADTIME::PT_ANYTIME, &asextHandle);
#endif
    if (!asextHandle)
    {
        LOG_ERROR(PLID, "asext dll handle not found!");
        return FALSE;
    }

    IMPORT_ASEXT_API(asext);

    RegisterAngelScriptMethods();
    return TRUE;
}

C_DLLEXPORT int Meta_Detach(PLUG_LOADTIME /*now*/, PL_UNLOAD_REASON /*reason*/)
{
    return TRUE;
}
