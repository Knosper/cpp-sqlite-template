#ifndef DB_SQLITE_HELPERS_HPP
#define DB_SQLITE_HELPERS_HPP

#include "database.hpp"
#include <sqlite3.h>
#include <string>

// NOTE: All helpers below access the shared SQLite connection directly.
// REQUIRES: the caller must hold Database::lock() for the entire operation
// sequence that includes these calls.  See the concurrency policy in database.hpp.

// Returns the text value of column idx, or "" if the column is NULL.
inline std::string col_text(sqlite3_stmt* stmt, int idx)
{
    const unsigned char* p = sqlite3_column_text(stmt, idx);
    return p ? reinterpret_cast<const char*>(p) : "";
}

// Prepares a statement against db; returns nullptr on failure.
// REQUIRES: caller holds Database::lock().
inline sqlite3_stmt* db_prepare(Database& db, const char* sql)
{
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db.get(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        return nullptr;
    return stmt;
}

// Executes a scalar integer query (e.g. SELECT COUNT(*) ...) and returns the result.
// REQUIRES: caller holds Database::lock().
inline int db_query_int(Database& db, const char* sql)
{
    sqlite3_stmt* stmt = db_prepare(db, sql);
    if (!stmt)
        return 0;
    int value = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW)
        value = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return value;
}

// Executes a scalar text query (e.g. SELECT col ... LIMIT 1) and returns the result.
// REQUIRES: caller holds Database::lock().
inline std::string db_query_text(Database& db, const char* sql)
{
    sqlite3_stmt* stmt = db_prepare(db, sql);
    if (!stmt)
        return "";
    std::string value;
    if (sqlite3_step(stmt) == SQLITE_ROW)
        value = col_text(stmt, 0);
    sqlite3_finalize(stmt);
    return value;
}

#endif
