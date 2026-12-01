#ifndef HEALTH_HEALTH_HPP
#define HEALTH_HEALTH_HPP

#include "status.hpp"
#include <string>

struct HealthResult
{
    AppStatus         app_status      = AppStatus::ERROR;
    HealthCheckStatus database_status = HealthCheckStatus::UNKNOWN;
    HealthCheckStatus feature_status  = HealthCheckStatus::UNKNOWN;
    std::string       message;
};

#endif
