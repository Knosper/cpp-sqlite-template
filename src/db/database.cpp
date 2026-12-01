#include "db/database.hpp"
#include "util/logger.hpp"

namespace
{
constexpr int BUSY_TIMEOUT_MS = 5000;
}

DbError::DbError(const std::string& what, int code) : std::runtime_error(what), code_(code) {}

void Connection::exec(const char* sql)
{
    char* err = nullptr;
    int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &err);
    if (rc == SQLITE_OK)
        return;

    std::string message = err ? err : sqlite3_errstr(rc);
    sqlite3_free(err);
    throw DbError("sqlite3_exec failed: " + message, rc);
}

void Connection::throw_error(const std::string& context, int code) const
{
    throw DbError(context + ": " + sqlite3_errmsg(db_), code);
}

Database::Database(const std::string& path)
{
    sqlite3* raw = nullptr;
    int rc = sqlite3_open(path.c_str(), &raw);
    db_.reset(raw); // sqlite3_open may allocate a handle even on failure
    if (rc != SQLITE_OK)
        throw DbError("Failed to open database '" + path + "': " + sqlite3_errmsg(raw), rc);

    sqlite3_busy_timeout(raw, BUSY_TIMEOUT_MS);

    Connection conn = connect();
    conn.exec("PRAGMA foreign_keys = ON;");
    conn.exec("PRAGMA journal_mode = WAL;"); // no-op for ":memory:"
    log_info("Database opened at: " + path);
}

Connection Database::connect()
{
    return Connection(db_.get(), mutex_);
}
