void PluginInit()
{
    g_Module.ScriptInfo.SetAuthor("assqlite");
    g_Module.ScriptInfo.SetContactInfo("https://github.com/metamod-svencoop/assqlite");

    // Stored under svencoop/scripts/plugins/store/test.db
    CSQLite@ pSQL = CSQLite("test.db", SQLiteMode(SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE));
    string err;
    pSQL.Exec("CREATE TABLE IF NOT EXISTS items (id INTEGER PRIMARY KEY, name TEXT);", err);
    pSQL.Exec("INSERT INTO items (name) VALUES ('crowbar');", err);

    CSQLGrid@ grid = null;
    if (pSQL.Exec("SELECT id, name FROM items;", grid, err) == SQLITE_OK && grid !is null)
    {
        for (uint r = 1; r < grid.Rows(); ++r)
        {
            string name;
            grid[r, 1].Get(name);
            array<uint8>@ bytes = grid[r, 1].GetBlob();
            g_Log.PrintF("row %u: id=%d name=%s bytes=%u\n", r, grid[r, 0].GetInt(), name, bytes !is null ? bytes.length() : 0);
        }
    }

    pSQL.Close();
}
