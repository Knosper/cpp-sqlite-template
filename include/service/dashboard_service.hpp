#ifndef SERVICE_DASHBOARD_SERVICE_HPP
#define SERVICE_DASHBOARD_SERVICE_HPP

#include "db/database.hpp"
#include <string>

class DashboardService
{
public:
    explicit DashboardService(Database& db);
    std::string get_dashboard_json() const;

private:
    Database& db_;
};

#endif
