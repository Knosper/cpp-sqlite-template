#ifndef APP_CONTEXT_HPP
#define APP_CONTEXT_HPP

#include "config.hpp"
#include "db/database.hpp"

struct AppContext
{
    const AppConfig& config;
    Database&        db;
};

#endif
