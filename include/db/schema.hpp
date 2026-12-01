#ifndef DB_SCHEMA_HPP
#define DB_SCHEMA_HPP

#include "database.hpp"

// Creates the tables if they do not exist yet.  Call once at startup.
void init_schema(Connection& conn);

#endif
