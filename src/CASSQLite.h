#pragma once

#include <string>

#include "CASBaseObject.h"
#include "CASSQLGrid.h"

struct sqlite3;
typedef int (*fnSqlCallBack)(void*, int, char**, char**);

class CASSQLite : public CASBaseGCObject
{
public:
    CASSQLite(CString* szPath, int iMode);
    ~CASSQLite() override;

    static CASSQLite* Factory(CString* szPath, int iMode);
    static int        Sqlite3Callback(void* param, int column_size, char* column_value[], char* column_name[]);

    int  Open();
    int  ExecSync(CString* sql, CASSQLGrid** gridOut, CString* errMsg);
    int  Exec(CString* sql, CString* errMsg);
    int  ExecWithCallBack(CString* sql, aslScriptFunction* pfnCallBack, void* any, CString* errMsg);
    void Close();

private:
    int Call(CString* sql, fnSqlCallBack pfnSqlCallBack, aslScriptFunction* pfnCallBack, void* any, CString* errMsg);

    sqlite3*     m_pDatabase  = nullptr;
    bool         m_bClosed    = false;
    bool         m_bAvailable = false;
    std::string  m_szStoredPath;
    int          m_iMode     = 0;
    asITypeInfo* m_pItemInfo = nullptr;
};
