#include "service/dashboard_service.hpp"
#include "db/dashboard_repository.hpp"

DashboardService::DashboardService(Database& db) : db_(db) {}

nlohmann::json DashboardService::get_dashboard() const
{
    Connection conn = db_.connect();
    // One read transaction, so all parts of the payload see the same snapshot
    // even if another process writes to the database file meanwhile.
    conn.exec("BEGIN;");
    try
    {
        nlohmann::json dashboard = build_dashboard_json(conn);
        conn.exec("COMMIT;");
        return dashboard;
    }
    catch (...)
    {
        sqlite3_exec(conn.handle(), "ROLLBACK;", nullptr, nullptr, nullptr);
        throw;
    }
}
