#ifndef DB_DASHBOARD_REPOSITORY_HPP
#define DB_DASHBOARD_REPOSITORY_HPP

#include "database.hpp"
#include <nlohmann/json.hpp>

// Reads the dashboard payload (stats, data, hosts, ports).  Throws DbError.
nlohmann::json build_dashboard_json(Connection& conn);

#endif
