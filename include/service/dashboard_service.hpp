#ifndef SERVICE_DASHBOARD_SERVICE_HPP
#define SERVICE_DASHBOARD_SERVICE_HPP

#include "db/database.hpp"
#include <nlohmann/json.hpp>

class DashboardService
{
public:
    explicit DashboardService(Database& db);

    // Returns the dashboard payload.  Throws DbError on database errors.
    nlohmann::json get_dashboard() const;

private:
    Database& db_;
};

#endif
