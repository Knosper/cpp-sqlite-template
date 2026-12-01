#ifndef DATABASE_HPP
#define DATABASE_HPP

#include <memory>
#include <mutex>
#include <sqlite3.h>
#include <stdexcept>
#include <string>

// Concurrency policy
// ==================
// One Database instance is shared by all request handlers, and cpp-httplib
// serves requests on several threads.  The raw sqlite3 handle is therefore
// only reachable through a Connection, which holds the database mutex for as
// long as it lives:
//
//     auto conn = db.connect();      // blocks until the mutex is free
//     Statement stmt(conn, "...");   // needs a Connection to exist
//
// Every function that touches SQLite takes a Connection&, so "the caller holds
// the lock" is checked by the compiler instead of by a comment.  Do not call
// connect() while the same thread already holds a Connection: std::mutex is
// not recursive.

// Thrown for every failed SQLite call.  Carries sqlite3_errmsg() and the
// result code.
class DbError : public std::runtime_error
{
public:
    DbError(const std::string& what, int code);
    int code() const noexcept
    {
        return code_;
    }

private:
    int code_;
};

class Database;

// Exclusive, locked access to the shared SQLite connection.
// Movable, not copyable.  Must not outlive the Database it came from.
class Connection
{
public:
    sqlite3* handle() const noexcept
    {
        return db_;
    }

    // Executes one or more SQL statements without results; throws DbError.
    void exec(const char* sql);

    // Throws DbError with sqlite3_errmsg() appended to context.
    [[noreturn]] void throw_error(const std::string& context, int code) const;

private:
    friend class Database;
    Connection(sqlite3* db, std::mutex& mutex) : lock_(mutex), db_(db) {}

    std::unique_lock<std::mutex> lock_;
    sqlite3* db_;
};

class Database
{
public:
    // Opens (or creates) the database at path and applies the connection
    // pragmas (WAL, foreign keys, busy timeout).  ":memory:" works for tests.
    explicit Database(const std::string& path);

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Acquires the database mutex; the returned Connection releases it.
    Connection connect();

private:
    struct Closer
    {
        void operator()(sqlite3* db) const noexcept
        {
            sqlite3_close(db);
        }
    };

    std::unique_ptr<sqlite3, Closer> db_;
    std::mutex mutex_;
};

#endif
