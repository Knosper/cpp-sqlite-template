#include "db/dashboard_repository.hpp"
#include "db/sqlite_helpers.hpp"
#include <nlohmann/json.hpp>
#include <sqlite3.h>
#include <string>

// Executes sql against db, calls row_fn for each result row, and returns a JSON array.
static nlohmann::json build_json_array(Database& db, const char* sql,
                                       nlohmann::json (*row_fn)(sqlite3_stmt*))
{
    nlohmann::json arr = nlohmann::json::array();
    sqlite3_stmt* stmt = db_prepare(db, sql);
    if (!stmt)
        return arr;
    while (sqlite3_step(stmt) == SQLITE_ROW)
        arr.push_back(row_fn(stmt));
    sqlite3_finalize(stmt);
    return arr;
}

static nlohmann::json data_row_to_json(sqlite3_stmt* stmt)
{
    return {{"id", sqlite3_column_int(stmt, 0)},
            {"target", col_text(stmt, 1)},
            {"status", col_text(stmt, 2)},
            {"created_at", col_text(stmt, 3)}};
}

static nlohmann::json host_row_to_json(sqlite3_stmt* stmt)
{
    return {{"id", sqlite3_column_int(stmt, 0)},
            {"ip", col_text(stmt, 1)},
            {"name", col_text(stmt, 2)}};
}

static nlohmann::json port_row_to_json(sqlite3_stmt* stmt)
{
    return {{"id", sqlite3_column_int(stmt, 0)},
            {"host", col_text(stmt, 1)},
            {"port", sqlite3_column_int(stmt, 2)},
            {"service", col_text(stmt, 3)}};
}

static nlohmann::json build_data_json(Database& db)
{
    return build_json_array(db,
                            "SELECT id, target, status, created_at "
                            "FROM data ORDER BY id DESC LIMIT 20;",
                            data_row_to_json);
}

static nlohmann::json build_hosts_json(Database& db)
{
    return build_json_array(db,
                            "SELECT id, ip, name "
                            "FROM hosts ORDER BY id DESC LIMIT 50;",
                            host_row_to_json);
}

static nlohmann::json build_ports_json(Database& db)
{
    return build_json_array(db,
                            "SELECT ports.id, hosts.ip, ports.port, ports.service "
                            "FROM ports "
                            "LEFT JOIN hosts ON hosts.id = ports.host_id "
                            "ORDER BY ports.id DESC LIMIT 100;",
                            port_row_to_json);
}

std::string build_dashboard_json(Database& db)
{
    int hosts = db_query_int(db, "SELECT COUNT(*) FROM hosts;");
    int ports = db_query_int(db, "SELECT COUNT(*) FROM ports;");
    int services = db_query_int(
        db,
        "SELECT COUNT(DISTINCT service) FROM ports WHERE service IS NOT NULL AND service != '';");
    std::string last_data =
        db_query_text(db, "SELECT created_at FROM data ORDER BY id DESC LIMIT 1;");

    nlohmann::json j;
    j["stats"] = {
        {"hosts", hosts}, {"ports", ports}, {"services", services}, {"lastData", last_data}};
    j["data"] = build_data_json(db);
    j["hosts"] = build_hosts_json(db);
    j["ports"] = build_ports_json(db);
    return j.dump();
}