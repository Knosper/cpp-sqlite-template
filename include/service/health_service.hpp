#ifndef SERVICE_HEALTH_SERVICE_HPP
#define SERVICE_HEALTH_SERVICE_HPP

#include "db/database.hpp"
#include <string>

class HealthService
{
public:
    explicit HealthService(Database& db);
    std::string get_health_json() const;

private:
    Database& db_;
};

#endif
