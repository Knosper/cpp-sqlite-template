#include "db/database.hpp"
#include "util/logger.hpp"
#include <stdexcept>

Database::Database(const std::string& path) : db(nullptr)
{
    if (sqlite3_open(path.c_str(), &db) != SQLITE_OK)
    {
        std::string error = sqlite3_errmsg(db);
        sqlite3_close(db);
        db = nullptr;
        throw std::runtime_error("Failed to open database: " + error);
    }
    log_info("Database opened at: " + path);
}

Database::~Database()
{
    if (db != nullptr)
        sqlite3_close(db);
}

sqlite3* Database::get() const
{
    return db;
}

std::unique_lock<std::mutex> Database::lock() const
{
    return std::unique_lock<std::mutex>(mutex_);
}