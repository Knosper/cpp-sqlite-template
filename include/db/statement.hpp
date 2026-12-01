#ifndef DB_STATEMENT_HPP
#define DB_STATEMENT_HPP

#include "database.hpp"
#include <memory>
#include <sqlite3.h>
#include <string>

// RAII wrapper for a prepared statement.  The statement is finalized when the
// object goes out of scope, also when an exception is thrown in between.
// Every SQLite error is thrown as DbError.
//
//     Statement stmt(conn, "SELECT id, name FROM hosts WHERE id > ?;");
//     stmt.bind(1, 10);
//     while (stmt.step())
//         use(stmt.column_int(0), stmt.column_text(1));
//
// A Statement keeps a reference to the Connection and must not outlive it.
class Statement
{
public:
    Statement(Connection& conn, const char* sql);

    // Advances to the next row.  Returns true for a row, false when done.
    bool step();

    // Resets the statement so it can be stepped again (bindings are kept).
    void reset();

    // Parameter indexes start at 1, as in sqlite3_bind_*.
    void bind(int idx, int value);
    void bind(int idx, sqlite3_int64 value);
    void bind(int idx, const std::string& value);
    void bind_null(int idx);

    // Column indexes start at 0, as in sqlite3_column_*.
    int column_int(int idx) const;
    sqlite3_int64 column_int64(int idx) const;
    std::string column_text(int idx) const; // "" for NULL
    bool column_is_null(int idx) const;

private:
    struct Finalizer
    {
        void operator()(sqlite3_stmt* stmt) const noexcept
        {
            sqlite3_finalize(stmt);
        }
    };

    void check_bind(int rc, int idx) const;

    Connection& conn_;
    std::unique_ptr<sqlite3_stmt, Finalizer> stmt_;
};

// Convenience helpers for single-value queries.  They throw DbError on SQL
// errors and std::runtime_error when the query returns no row.
int query_int(Connection& conn, const char* sql);
std::string query_text(Connection& conn, const char* sql);

#endif
