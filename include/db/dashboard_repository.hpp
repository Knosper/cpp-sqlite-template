#ifndef DB_DASHBOARD_REPOSITORY_HPP
#define DB_DASHBOARD_REPOSITORY_HPP

#include "database.hpp"
#include <nlohmann/json.hpp>

// REQUIRES: caller holds Database::lock() for the duration of this call.
nlohmann::json build_dashboard_json(Database& db);

#endif