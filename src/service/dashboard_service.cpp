#include "service/dashboard_service.hpp"
#include "db/dashboard_repository.hpp"

DashboardService::DashboardService(Database& db) : db_(db) {}

std::string DashboardService::get_dashboard_json() const
{
    auto db_lock = db_.lock();
    return build_dashboard_json(db_);
}
