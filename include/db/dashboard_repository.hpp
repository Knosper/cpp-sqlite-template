#ifndef DB_DASHBOARD_REPOSITORY_HPP
#define DB_DASHBOARD_REPOSITORY_HPP

#include "database.hpp"
#include <string>

// REQUIRES: caller holds Database::lock() for the duration of this call.
std::string build_dashboard_json(Database& db);

#endif