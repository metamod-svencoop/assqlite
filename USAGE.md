# SQLite3 in AngelScript (assqlite)

Exposes SQLite3 database access (`CSQLite`, `CSQLGrid`, `CSQLItem`, `SQLiteMode`, `SQLiteResult`, and `fnSQLiteCallback`) to Sven Co-op AngelScript map scripts and plugins.

## Preprocessor Macro

Use `METAMOD_PLUGIN_ASSQLITE` to detect `assqlite`:

```angelscript
#if METAMOD_PLUGIN_ASSQLITE
    // SQLite3 support is available
#endif
```

## Storage Path Sandbox

File-backed databases (opened without `SQLITE_OPEN_URI` or `SQLITE_OPEN_MEMORY`) are confined to:

```text
svencoop/scripts/plugins/store/
```

Parent subdirectories inside `store/` are created automatically. Paths that attempt to escape `store/` (e.g. `..`) are rejected.

## API Summary

### Enums
- `SQLiteResult`: standard SQLite result codes (`SQLITE_OK`, `SQLITE_ERROR`, ..., `SQLITE_DONE`, plus `SQLITE_CLOSED = 999`).
- `SQLiteMode`: standard SQLite `sqlite3_open_v2` flags (`SQLITE_OPEN_READONLY`, `SQLITE_OPEN_READWRITE`, `SQLITE_OPEN_CREATE`, `SQLITE_OPEN_URI`, `SQLITE_OPEN_MEMORY`, etc.).

### Classes & Callback
- `CSQLItem`:
  - `void Get(string& out buffer)`
  - `int GetInt()`, `int64 GetLong()`, `uint GetUInt()`, `uint64 GetULong()`, `double GetReal()`
  - `array<uint8>@ GetBlob()` — returns raw bytes as an AngelScript `array<uint8>@` (or `null` when `IsNull()` is true)
  - `bool IsNull()`
- `CSQLGrid`:
  - `CSQLItem@ Get(uint row, uint column)` / `CSQLItem@ opIndex(uint row, uint column)`
  - `uint Rows()`, `uint Columns()`
  - Note: row `0` holds column names and rows `1 .. Rows() - 1` hold result rows (matching `sqlite3_get_table`).
- `funcdef void fnSQLiteCallback(any@ pParam, int iColumnSize, array<CSQLItem@>@ aryColumnValue, array<CSQLItem@>@ aryColumnName)`
- `CSQLite`:
  - `CSQLite@ CSQLite(string& in path, SQLiteMode iMode)`
  - `SQLiteResult Exec(string& in sql, string& out errMsg)`
  - `SQLiteResult Exec(string& in sql, CSQLGrid@& out aryResult, string& out errMsg)`
  - `SQLiteResult Exec(string& in sql, fnSQLiteCallback@ pCallback, any@ pCallBackparam, string& out errMsg)`
  - `void Close()`

## Example

See [examples/CSQLite.as](examples/CSQLite.as).
