#ifndef HEALTH_STATUS_HPP
#define HEALTH_STATUS_HPP

#include <string>

enum class AppStatus
{
    OK,
    DEGRADED,
    ERROR
};

enum class HealthCheckStatus
{
    OK,
    MISSING,
    ERROR,
    UNKNOWN
};

inline std::string to_string(AppStatus status)
{
    switch (status)
    {
    case AppStatus::OK:
        return "ok";
    case AppStatus::DEGRADED:
        return "degraded";
    case AppStatus::ERROR:
        return "error";
    }

    return "error";
}

inline std::string to_string(HealthCheckStatus status)
{
    switch (status)
    {
    case HealthCheckStatus::OK:
        return "ok";
    case HealthCheckStatus::MISSING:
        return "missing";
    case HealthCheckStatus::ERROR:
        return "error";
    case HealthCheckStatus::UNKNOWN:
        return "unknown";
    }

    return "unknown";
}

#endif
