#include "db/dashboard_repository.hpp"
#include "db/statement.hpp"

// Runs sql and converts every result row with row_fn into a JSON array.
static nlohmann::json build_json_array(Connection& conn, const char* sql,
                                       nlohmann::json (*row_fn)(const Statement&))
{
    nlohmann::json arr = nlohmann::json::array();
    Statement stmt(conn, sql);
    while (stmt.step())
        arr.push_back(row_fn(stmt));
    return arr;
}

static nlohmann::json data_row_to_json(const Statement& stmt)
{
    return {{"id", stmt.column_int64(0)},
            {"target", stmt.column_text(1)},
            {"status", stmt.column_text(2)},
            {"created_at", stmt.column_text(3)}};
}

static nlohmann::json host_row_to_json(const Statement& stmt)
{
    return {
        {"id", stmt.column_int64(0)}, {"ip", stmt.column_text(1)}, {"name", stmt.column_text(2)}};
}

static nlohmann::json port_row_to_json(const Statement& stmt)
{
    return {{"id", stmt.column_int64(0)},
            {"host", stmt.column_text(1)},
            {"port", stmt.column_int(2)},
            {"service", stmt.column_text(3)}};
}

static nlohmann::json build_stats_json(Connection& conn)
{
    return {{"hosts", query_int(conn, "SELECT COUNT(*) FROM hosts;")},
            {"ports", query_int(conn, "SELECT COUNT(*) FROM ports;")},
            {"services", query_int(conn, "SELECT COUNT(DISTINCT service) FROM ports "
                                         "WHERE service IS NOT NULL AND service != '';")},
            {"lastData", query_text(conn, "SELECT COALESCE((SELECT created_at FROM data "
                                          "ORDER BY id DESC LIMIT 1), '');")}};
}

nlohmann::json build_dashboard_json(Connection& conn)
{
    nlohmann::json j;
    j["stats"] = build_stats_json(conn);
    j["data"] = build_json_array(conn,
                                 "SELECT id, target, status, created_at "
                                 "FROM data ORDER BY id DESC LIMIT 20;",
                                 data_row_to_json);
    j["hosts"] = build_json_array(conn, "SELECT id, ip, name FROM hosts ORDER BY id DESC LIMIT 50;",
                                  host_row_to_json);
    j["ports"] = build_json_array(conn,
                                  "SELECT ports.id, hosts.ip, ports.port, ports.service "
                                  "FROM ports LEFT JOIN hosts ON hosts.id = ports.host_id "
                                  "ORDER BY ports.id DESC LIMIT 100;",
                                  port_row_to_json);
    return j;
}
