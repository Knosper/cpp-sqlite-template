#ifndef DATABASE_HPP
#define DATABASE_HPP

#include <mutex>
#include <string>
#include <sqlite3.h>

// Concurrency policy
// ==================
// This project uses a single shared Database instance across all request handlers.
// cpp-httplib serves requests on multiple threads, so every sequence of SQLite
// operations that must be atomic must hold the Database mutex for its full duration.
//
// Rule: call db.lock() and keep the returned std::unique_lock alive for the
// entire DB operation sequence.  Do NOT call db.lock() inside a function that
// already holds it — std::mutex is not recursive.
//
// All functions in sqlite_helpers.hpp and all direct db.get() call sites
// document this requirement with "REQUIRES: caller holds Database::lock()".
// init_schema() is exempt because it is called once before the server starts
// (single-threaded context).

class Database
{
private:
    sqlite3*           db;
    mutable std::mutex mutex_;

public:
    Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    sqlite3* get() const;

    // Acquires the database mutex and returns a scoped lock.
    // Hold the returned lock for the entire duration of a DB operation sequence
    // to serialise concurrent access to the shared SQLite connection.
    std::unique_lock<std::mutex> lock() const;
};

#endif