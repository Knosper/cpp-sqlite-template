#include "db/schema.hpp"
#include "util/logger.hpp"
#include <stdexcept>
#include <string>
#include <sqlite3.h>

static void exec_sql(Database& db, const std::string& sql)
{
    char* err = nullptr;

    if (sqlite3_exec(db.get(), sql.c_str(), nullptr, nullptr, &err) != SQLITE_OK)
    {
        std::string error = err ? err : "unknown sqlite error";
        sqlite3_free(err);
        throw std::runtime_error(error);
    }
}

void init_schema(Database& db)
{
    exec_sql(db, "CREATE TABLE IF NOT EXISTS data ("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                 "target TEXT,"
                 "status TEXT,"
                 "created_at TEXT DEFAULT CURRENT_TIMESTAMP"
                 ");");

    exec_sql(db, "CREATE TABLE IF NOT EXISTS hosts ("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                 "ip TEXT,"
                 "name TEXT"
                 ");");

    exec_sql(db, "CREATE TABLE IF NOT EXISTS ports ("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                 "host_id INTEGER,"
                 "port INTEGER,"
                 "service TEXT"
                 ");");

    log_info("Schema initialized");
}