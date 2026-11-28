#include <extdll.h>
#include <meta_api.h>
#include <sqlite3.h>

#include <cstdio>
#include <cstring>

#ifdef _WIN32
#    include <windows.h>
#else
#    include <dlfcn.h>
#endif

namespace
{
void MockLogError(plid_t /*plid*/, const char* /*fmt*/, ...)
{
}

void MockLogMessage(plid_t /*plid*/, const char* /*fmt*/, ...)
{
}

#ifdef _WIN32
using LibHandle = HMODULE;
LibHandle OpenLib(const char* path)
{
    return LoadLibraryA(path);
}
void* GetSym(LibHandle h, const char* name)
{
    return reinterpret_cast<void*>(GetProcAddress(h, name));
}
void CloseLib(LibHandle h)
{
    if (h)
        FreeLibrary(h);
}
#else
using LibHandle = void*;
LibHandle OpenLib(const char* path)
{
    return dlopen(path, RTLD_NOW);
}
void* GetSym(LibHandle h, const char* name)
{
    return dlsym(h, name);
}
void CloseLib(LibHandle h)
{
    if (h)
        dlclose(h);
}
#endif

bool VerifyStaticSQLite()
{
    sqlite3* db = nullptr;
    if (sqlite3_open_v2(":memory:", &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_MEMORY, nullptr) != SQLITE_OK || !db)
    {
        std::fprintf(stderr, "sqlite3_open_v2 failed\n");
        return false;
    }

    char* err = nullptr;
    if (sqlite3_exec(db, "CREATE TABLE t(id INT, name TEXT); INSERT INTO t VALUES (42, 'svencoop');", nullptr, nullptr, &err) != SQLITE_OK)
    {
        std::fprintf(stderr, "sqlite3_exec failed: %s\n", err ? err : "(null)");
        if (err)
            sqlite3_free(err);
        sqlite3_close(db);
        return false;
    }

    char** result = nullptr;
    int    rows   = 0;
    int    cols   = 0;
    if (sqlite3_get_table(db, "SELECT id, name FROM t;", &result, &rows, &cols, &err) != SQLITE_OK)
    {
        std::fprintf(stderr, "sqlite3_get_table failed: %s\n", err ? err : "(null)");
        if (err)
            sqlite3_free(err);
        sqlite3_close(db);
        return false;
    }

    const bool ok = (rows == 1 && cols == 2 && result && result[2] && std::strcmp(result[2], "42") == 0 && result[3] && std::strcmp(result[3], "svencoop") == 0);
    sqlite3_free_table(result);
    sqlite3_close(db);
    if (!ok)
        std::fprintf(stderr, "unexpected SQLite query result\n");
    return ok;
}
} // namespace

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::fprintf(stderr, "usage: mmfg_test_assqlite <path-to-assqlite>\n");
        return 1;
    }

    if (!VerifyStaticSQLite())
        return 1;

    LibHandle lib = OpenLib(argv[1]);
    if (!lib)
    {
        std::fprintf(stderr, "failed to load %s\n", argv[1]);
        return 1;
    }

    using GiveFnptrsFn = void(WINAPI*)(enginefuncs_t*, globalvars_t*);
    using MetaQueryFn  = int (*)(const char*, plugin_info_t**, mutil_funcs_t*);
    using MetaAttachFn = int (*)(PLUG_LOADTIME, META_FUNCTIONS*, meta_globals_t*, gamedll_funcs_t*);
    using MetaDetachFn = int (*)(PLUG_LOADTIME, PL_UNLOAD_REASON);

    auto giveFn = reinterpret_cast<GiveFnptrsFn>(GetSym(lib, "GiveFnptrsToDll"));
#if defined(_WIN32) && !defined(_WIN64)
    if (!giveFn)
        giveFn = reinterpret_cast<GiveFnptrsFn>(GetSym(lib, "_GiveFnptrsToDll@8"));
#endif
    auto queryFn  = reinterpret_cast<MetaQueryFn>(GetSym(lib, "Meta_Query"));
    auto attachFn = reinterpret_cast<MetaAttachFn>(GetSym(lib, "Meta_Attach"));
    auto detachFn = reinterpret_cast<MetaDetachFn>(GetSym(lib, "Meta_Detach"));

    if (!giveFn || !queryFn || !attachFn || !detachFn)
    {
        std::fprintf(stderr, "missing required Metamod exports\n");
        CloseLib(lib);
        return 1;
    }

    mutil_funcs_t mutil = {};
    mutil.pfnLogError   = &MockLogError;
    mutil.pfnLogMessage = &MockLogMessage;

    plugin_info_t* info = nullptr;
    if (queryFn("5:13", &info, &mutil) != FALSE)
    {
        std::fprintf(stderr, "Meta_Query should reject 5:13\n");
        CloseLib(lib);
        return 1;
    }

    info = nullptr;
    if (queryFn("5:18", &info, &mutil) != TRUE || !info || std::strcmp(info->logtag, "ASSQLITE") != 0)
    {
        std::fprintf(stderr, "Meta_Query(5:18) failed\n");
        CloseLib(lib);
        return 1;
    }

    CloseLib(lib);
    return 0;
}
