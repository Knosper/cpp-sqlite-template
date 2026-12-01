#include "service/health_service.hpp"
#include "db/statement.hpp"
#include "feature/feature.hpp"
#include "util/logger.hpp"

static HealthCheckStatus check_database(Database& db)
{
    try
    {
        Connection conn = db.connect();
        query_int(conn, "SELECT 1;");
        return HealthCheckStatus::OK;
    }
    catch (const std::exception& e)
    {
        log_error(std::string("Health check: database: ") + e.what());
        return HealthCheckStatus::ERROR;
    }
}

static HealthCheckStatus check_feature()
{
    return is_feature_available() ? HealthCheckStatus::OK : HealthCheckStatus::MISSING;
}

static void resolve_app_status(HealthResult& result)
{
    if (result.database_status == HealthCheckStatus::ERROR)
    {
        result.app_status = AppStatus::ERROR;
        result.message = "database unavailable";
    }
    else if (result.feature_status == HealthCheckStatus::MISSING)
    {
        result.app_status = AppStatus::DEGRADED;
        result.message = "feature not available";
    }
    else
    {
        result.app_status = AppStatus::OK;
    }
}

HealthService::HealthService(Database& db) : db_(db) {}

HealthResult HealthService::check() const
{
    HealthResult result;
    result.database_status = check_database(db_);
    result.feature_status = check_feature();
    resolve_app_status(result);
    return result;
}
