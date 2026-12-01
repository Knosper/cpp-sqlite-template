#include "db/schema.hpp"
#include "util/logger.hpp"

void init_schema(Connection& conn)
{
    conn.exec("CREATE TABLE IF NOT EXISTS data ("
              "id INTEGER PRIMARY KEY,"
              "target TEXT,"
              "status TEXT,"
              "created_at TEXT DEFAULT CURRENT_TIMESTAMP"
              ");");

    conn.exec("CREATE TABLE IF NOT EXISTS hosts ("
              "id INTEGER PRIMARY KEY,"
              "ip TEXT,"
              "name TEXT"
              ");");

    conn.exec("CREATE TABLE IF NOT EXISTS ports ("
              "id INTEGER PRIMARY KEY,"
              "host_id INTEGER REFERENCES hosts(id) ON DELETE CASCADE,"
              "port INTEGER,"
              "service TEXT"
              ");");

    log_info("Schema initialized");
}
