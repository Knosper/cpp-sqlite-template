#include "service/health_service.hpp"
#include "http/api_health.hpp"

HealthService::HealthService(Database& db) : db_(db) {}

std::string HealthService::get_health_json() const
{
    auto db_lock = db_.lock();
    HealthResult health = get_health_result(db_);
    return build_health_json(health);
}
