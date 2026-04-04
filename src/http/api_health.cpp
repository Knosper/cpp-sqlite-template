#include "http/api_health.hpp"
#include "feature/feature.hpp"
#include "util/logger.hpp"
#include <nlohmann/json.hpp>
#include <sqlite3.h>

static void resolve_app_status(HealthResult& result)
{
    if (result.database_status == HealthCheckStatus::Error)
    {
        result.app_status = AppStatus::Error;
        result.message = "database unavailable";
    }
    else if (result.feature_status == HealthCheckStatus::Missing)
    {
        result.app_status = AppStatus::Degraded;
        result.message = "feature not available";
        log_warn("Health check: feature not available");
    }
    else
    {
        result.app_status = AppStatus::Ok;
    }
}

static HealthCheckStatus check_database_health(sqlite3* handle)
{
    if (handle == nullptr)
    {
        log_error("Health check: database handle is null");
        return HealthCheckStatus::Error;
    }

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(handle, "SELECT 1", -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
    {
        log_error(std::string("Health check: sqlite3_prepare_v2 failed: ") +
                  sqlite3_errmsg(handle));
        sqlite3_finalize(stmt);
        return HealthCheckStatus::Error;
    }

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW)
    {
        log_error(std::string("Health check: sqlite3_step failed (code ") + std::to_string(rc) +
                  "): " + sqlite3_errmsg(handle));
        sqlite3_finalize(stmt);
        return HealthCheckStatus::Error;
    }

    sqlite3_finalize(stmt);
    return HealthCheckStatus::Ok;
}

static HealthCheckStatus check_feature_health()
{
    return is_feature_available() ? HealthCheckStatus::Ok : HealthCheckStatus::Missing;
}

HealthResult get_health_result(Database& db)
{
    // REQUIRES: caller holds Database::lock() — db.get() is accessed directly below.
    HealthResult result;

    result.database_status = check_database_health(db.get());
    result.feature_status = check_feature_health();
    result.message = "";

    resolve_app_status(result);

    return result;
}

std::string build_health_json(const HealthResult& health)
{
    nlohmann::json j;
    j["status"] = to_string(health.app_status);
    j["checks"] = {{"database", to_string(health.database_status)},
                   {"feature", to_string(health.feature_status)}};
    j["message"] = health.message;
    return j.dump();
}