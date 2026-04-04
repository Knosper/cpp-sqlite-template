#ifndef HTTP_API_HEALTH_HPP
#define HTTP_API_HEALTH_HPP

#include <string>
#include "db/database.hpp"
#include "health/health.hpp"

// REQUIRES: caller holds Database::lock() for the duration of this call.
HealthResult get_health_result(Database& db);
std::string build_health_json(const HealthResult& health);

#endif