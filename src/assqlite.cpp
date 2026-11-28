#include "assqlite.h"

#include <extdll.h>
#include <meta_api.h>

#include <signatures_template.h>
#include <asext_api.h>
#include <angelscript.h>

#include "CASSQLGrid.h"
#include "CASSQLItem.h"
#include "CASSQLite.h"

namespace
{
template <typename T>
void RegisterRefObject(CASDocumentation* pASDoc, const char* szName)
{
    asSFuncPtr reg;
    reg = asMETHOD(T, AddRef);
    ASEXT_RegisterObjectBehaviourEx(pASDoc, "AddRef", szName, asBEHAVE_ADDREF, "void AddRef()", &reg, asCALL_THISCALL);
    reg = asMETHOD(T, Release);
    ASEXT_RegisterObjectBehaviourEx(pASDoc, "Release", szName, asBEHAVE_RELEASE, "void Release()", &reg, asCALL_THISCALL);
}

template <typename T>
void RegisterGCObject(CASDocumentation* pASDoc, const char* szName)
{
    RegisterRefObject<T>(pASDoc, szName);
    asSFuncPtr reg;
    reg = asMETHOD(T, SetGCFlag);
    ASEXT_RegisterObjectBehaviourEx(pASDoc, "Set GC Flag", szName, asBEHAVE_SETGCFLAG, "void SetGCFlag()", &reg, asCALL_THISCALL);
    reg = asMETHOD(T, GetGCFlag);
    ASEXT_RegisterObjectBehaviourEx(pASDoc, "Get GC Flag", szName, asBEHAVE_GETGCFLAG, "bool GetGCFlag() const", &reg, asCALL_THISCALL);
    reg = asMETHOD(T, GetRefCount);
    ASEXT_RegisterObjectBehaviourEx(pASDoc, "Get reference count", szName, asBEHAVE_GETREFCOUNT, "int GetRefCount() const", &reg, asCALL_THISCALL);
    reg = asMETHOD(T, EnumReferences);
    ASEXT_RegisterObjectBehaviourEx(pASDoc, "Enumerate references held by this class", szName, asBEHAVE_ENUMREFS, "void EnumReferences(int& in)", &reg, asCALL_THISCALL);
    reg = asMETHOD(T, ReleaseReferences);
    ASEXT_RegisterObjectBehaviourEx(pASDoc, "Release all references held by this class", szName, asBEHAVE_RELEASEREFS, "void ReleaseReferences(int& in)", &reg, asCALL_THISCALL);
}
} // namespace

#define ASSQLITE_REGISTER_METHOD(r, d, e, c, m, cc, mm, call) \
    r = asMETHOD(cc, mm);                                     \
    ASEXT_RegisterObjectMethodEx(d, e, c, m, &r, call)

void RegisterAngelScriptMethods()
{
    ASEXT_RegisterScriptBuilderDefineCallback([](CScriptBuilder* pScriptBuilder) {
        ASEXT_CScriptBuilder_DefineWord(pScriptBuilder, "METAMOD_PLUGIN_ASSQLITE");
    });

    ASEXT_RegisterDocInitCallback([](CASDocumentation* pASDoc) {
        asSFuncPtr reg;

        // SQLiteResult enum
        ASEXT_RegisterEnum(pASDoc, "SQLite Return Value", "SQLiteResult", 0);
        ASEXT_RegisterEnumValue(pASDoc, "Successful result", "SQLiteResult", "SQLITE_OK", 0);
        ASEXT_RegisterEnumValue(pASDoc, "Generic error", "SQLiteResult", "SQLITE_ERROR", 1);
        ASEXT_RegisterEnumValue(pASDoc, "Internal logic error in SQLite", "SQLiteResult", "SQLITE_INTERNAL", 2);
        ASEXT_RegisterEnumValue(pASDoc, "Access permission denied", "SQLiteResult", "SQLITE_PERM", 3);
        ASEXT_RegisterEnumValue(pASDoc, "Callback routine requested an abort", "SQLiteResult", "SQLITE_ABORT", 4);
        ASEXT_RegisterEnumValue(pASDoc, "The database file is locked", "SQLiteResult", "SQLITE_BUSY", 5);
        ASEXT_RegisterEnumValue(pASDoc, "A table in the database is locked", "SQLiteResult", "SQLITE_LOCKED", 6);
        ASEXT_RegisterEnumValue(pASDoc, "A malloc() failed", "SQLiteResult", "SQLITE_NOMEM", 7);
        ASEXT_RegisterEnumValue(pASDoc, "Attempt to write a readonly database", "SQLiteResult", "SQLITE_READONLY", 8);
        ASEXT_RegisterEnumValue(pASDoc, "Operation terminated by sqlite3_interrupt()", "SQLiteResult", "SQLITE_INTERRUPT", 9);
        ASEXT_RegisterEnumValue(pASDoc, "Some kind of disk I/O error occurred", "SQLiteResult", "SQLITE_IOERR", 10);
        ASEXT_RegisterEnumValue(pASDoc, "The database disk image is malformed", "SQLiteResult", "SQLITE_CORRUPT", 11);
        ASEXT_RegisterEnumValue(pASDoc, "Unknown opcode in sqlite3_file_control()", "SQLiteResult", "SQLITE_NOTFOUND", 12);
        ASEXT_RegisterEnumValue(pASDoc, "Insertion failed because database is full", "SQLiteResult", "SQLITE_FULL", 13);
        ASEXT_RegisterEnumValue(pASDoc, "Unable to open the database file", "SQLiteResult", "SQLITE_CANTOPEN", 14);
        ASEXT_RegisterEnumValue(pASDoc, "Database lock protocol error", "SQLiteResult", "SQLITE_PROTOCOL", 15);
        ASEXT_RegisterEnumValue(pASDoc, "Internal use only", "SQLiteResult", "SQLITE_EMPTY", 16);
        ASEXT_RegisterEnumValue(pASDoc, "The database schema changed", "SQLiteResult", "SQLITE_SCHEMA", 17);
        ASEXT_RegisterEnumValue(pASDoc, "String or BLOB exceeds size limit", "SQLiteResult", "SQLITE_TOOBIG", 18);
        ASEXT_RegisterEnumValue(pASDoc, "Abort due to constraint violation", "SQLiteResult", "SQLITE_CONSTRAINT", 19);
        ASEXT_RegisterEnumValue(pASDoc, "Data type mismatch", "SQLiteResult", "SQLITE_MISMATCH", 20);
        ASEXT_RegisterEnumValue(pASDoc, "Library used incorrectly", "SQLiteResult", "SQLITE_MISUSE", 21);
        ASEXT_RegisterEnumValue(pASDoc, "Uses OS features not supported on host", "SQLiteResult", "SQLITE_NOLFS", 22);
        ASEXT_RegisterEnumValue(pASDoc, "Authorization denied", "SQLiteResult", "SQLITE_AUTH", 23);
        ASEXT_RegisterEnumValue(pASDoc, "Not used", "SQLiteResult", "SQLITE_FORMAT", 24);
        ASEXT_RegisterEnumValue(pASDoc, "2nd parameter to sqlite3_bind out of range", "SQLiteResult", "SQLITE_RANGE", 25);
        ASEXT_RegisterEnumValue(pASDoc, "File opened that is not a database file", "SQLiteResult", "SQLITE_NOTADB", 26);
        ASEXT_RegisterEnumValue(pASDoc, "Notifications from sqlite3_log()", "SQLiteResult", "SQLITE_NOTICE", 27);
        ASEXT_RegisterEnumValue(pASDoc, "Warnings from sqlite3_log()", "SQLiteResult", "SQLITE_WARNING", 28);
        ASEXT_RegisterEnumValue(pASDoc, "sqlite3_step() has another row ready", "SQLiteResult", "SQLITE_ROW", 100);
        ASEXT_RegisterEnumValue(pASDoc, "sqlite3_step() has finished executing", "SQLiteResult", "SQLITE_DONE", 101);
        ASEXT_RegisterEnumValue(pASDoc, "Database has been closed", "SQLiteResult", "SQLITE_CLOSED", 999);

        // SQLiteMode enum
        ASEXT_RegisterEnum(pASDoc, "SQLite Open Mode", "SQLiteMode", 0);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_READONLY", 0x00000001);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_READWRITE", 0x00000002);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_CREATE", 0x00000004);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_DELETEONCLOSE", 0x00000008);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_EXCLUSIVE", 0x00000010);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_AUTOPROXY", 0x00000020);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_URI", 0x00000040);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_MEMORY", 0x00000080);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_MAIN_DB", 0x00000100);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_TEMP_DB", 0x00000200);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_TRANSIENT_DB", 0x00000400);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_MAIN_JOURNAL", 0x00000800);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_TEMP_JOURNAL", 0x00001000);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_SUBJOURNAL", 0x00002000);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_SUPER_JOURNAL", 0x00004000);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_NOMUTEX", 0x00008000);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_FULLMUTEX", 0x00010000);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_SHAREDCACHE", 0x00020000);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_PRIVATECACHE", 0x00040000);
        ASEXT_RegisterEnumValue(pASDoc, "VFS only", "SQLiteMode", "SQLITE_OPEN_WAL", 0x00080000);
        ASEXT_RegisterEnumValue(pASDoc, "Ok for sqlite3_open_v2()", "SQLiteMode", "SQLITE_OPEN_NOFOLLOW", 0x01000000);
        ASEXT_RegisterEnumValue(pASDoc, "Extended result codes", "SQLiteMode", "SQLITE_OPEN_EXRESCODE", 0x02000000);

        // CSQLItem
        ASEXT_RegisterObjectType(pASDoc, "SQL Item", "CSQLItem", 0, asOBJ_REF | asOBJ_GC);
        RegisterGCObject<CASSQLItem>(pASDoc, "CSQLItem");
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get string", "CSQLItem", "void Get(string&out buffer)", CASSQLItem, Get, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get int64", "CSQLItem", "int64 GetLong()", CASSQLItem, GetInt64, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get int", "CSQLItem", "int GetInt()", CASSQLItem, GetInt, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get uint64", "CSQLItem", "uint64 GetULong()", CASSQLItem, GetUInt64, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get uint", "CSQLItem", "uint GetUInt()", CASSQLItem, GetUInt, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get real", "CSQLItem", "double GetReal()", CASSQLItem, GetReal, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get blob bytes", "CSQLItem", "array<uint8>@ GetBlob()", CASSQLItem, GetBlob, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Is null", "CSQLItem", "bool IsNull()", CASSQLItem, IsNull, asCALL_THISCALL);

        // CSQLGrid
        ASEXT_RegisterObjectType(pASDoc, "SQL Grid", "CSQLGrid", 0, asOBJ_REF | asOBJ_GC);
        RegisterGCObject<CASSQLGrid>(pASDoc, "CSQLGrid");
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get CSQLItem", "CSQLGrid", "CSQLItem@ Get(uint row, uint column)", CASSQLGrid, Get, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get CSQLItem", "CSQLGrid", "CSQLItem@ opIndex(uint row, uint column)", CASSQLGrid, Get, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get Rows", "CSQLGrid", "uint Rows()", CASSQLGrid, Rows, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Get Columns", "CSQLGrid", "uint Columns()", CASSQLGrid, Columns, asCALL_THISCALL);

        // fnSQLiteCallback
        ASEXT_RegisterFuncDef(pASDoc, "SQLite Callback", "void fnSQLiteCallback(any@ pParam, int iColumnSize, array<CSQLItem@>@ aryColumnValue, array<CSQLItem@>@ aryColumnName)");

        // CSQLite
        ASEXT_RegisterObjectType(pASDoc, "SQLite", "CSQLite", 0, asOBJ_REF | asOBJ_GC);
        reg = asFUNCTION(CASSQLite::Factory);
        ASEXT_RegisterObjectBehaviourEx(pASDoc, "Factory", "CSQLite", asBEHAVE_FACTORY, "CSQLite@ CSQLite(string&in path, SQLiteMode iMode)", &reg, asCALL_CDECL);
        RegisterGCObject<CASSQLite>(pASDoc, "CSQLite");
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Execute SQL", "CSQLite", "SQLiteResult Exec(string&in sql, string&out errMsg)", CASSQLite, Exec, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Execute SQL In Sync", "CSQLite", "SQLiteResult Exec(string&in sql, CSQLGrid@&out aryResult, string&out errMsg)", CASSQLite, ExecSync, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Execute SQL With Callback", "CSQLite", "SQLiteResult Exec(string&in sql, fnSQLiteCallback@ pCallback, any@ pCallBackparam, string&out errMsg)", CASSQLite, ExecWithCallBack, asCALL_THISCALL);
        ASSQLITE_REGISTER_METHOD(reg, pASDoc, "Close SQL", "CSQLite", "void Close()", CASSQLite, Close, asCALL_THISCALL);
    });
}

#undef ASSQLITE_REGISTER_METHOD
