#ifndef SERVICE_HEALTH_SERVICE_HPP
#define SERVICE_HEALTH_SERVICE_HPP

#include "db/database.hpp"
#include "health/health.hpp"

class HealthService
{
public:
    explicit HealthService(Database& db);

    // Runs all health checks.  Never throws for failed checks: they are
    // reported in the result instead.
    HealthResult check() const;

private:
    Database& db_;
};

#endif
