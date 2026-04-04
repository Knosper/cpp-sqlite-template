#ifndef DB_SCHEMA_HPP
#define DB_SCHEMA_HPP

#include "database.hpp"

// Initialises the database schema (CREATE TABLE IF NOT EXISTS).
// Must be called once before the HTTP server starts accepting requests
// (single-threaded context — no Database::lock() required).
void init_schema(Database& db);

#endif