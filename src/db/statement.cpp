#include "db/statement.hpp"

Statement::Statement(Connection& conn, const char* sql) : conn_(conn)
{
    sqlite3_stmt* raw = nullptr;
    int rc = sqlite3_prepare_v2(conn.handle(), sql, -1, &raw, nullptr);
    stmt_.reset(raw);
    if (rc != SQLITE_OK)
        conn.throw_error(std::string("prepare failed for \"") + sql + "\"", rc);
}

bool Statement::step()
{
    int rc = sqlite3_step(stmt_.get());
    if (rc == SQLITE_ROW)
        return true;
    if (rc == SQLITE_DONE)
        return false;
    conn_.throw_error(std::string("step failed for \"") + sqlite3_sql(stmt_.get()) + "\"", rc);
}

void Statement::reset()
{
    sqlite3_reset(stmt_.get());
}

void Statement::check_bind(int rc, int idx) const
{
    if (rc != SQLITE_OK)
        conn_.throw_error("bind failed for parameter " + std::to_string(idx), rc);
}

void Statement::bind(int idx, int value)
{
    check_bind(sqlite3_bind_int(stmt_.get(), idx, value), idx);
}

void Statement::bind(int idx, sqlite3_int64 value)
{
    check_bind(sqlite3_bind_int64(stmt_.get(), idx, value), idx);
}

void Statement::bind(int idx, const std::string& value)
{
    check_bind(sqlite3_bind_text(stmt_.get(), idx, value.c_str(), static_cast<int>(value.size()),
                                 SQLITE_TRANSIENT),
               idx);
}

void Statement::bind_null(int idx)
{
    check_bind(sqlite3_bind_null(stmt_.get(), idx), idx);
}

int Statement::column_int(int idx) const
{
    return sqlite3_column_int(stmt_.get(), idx);
}

sqlite3_int64 Statement::column_int64(int idx) const
{
    return sqlite3_column_int64(stmt_.get(), idx);
}

std::string Statement::column_text(int idx) const
{
    const unsigned char* p = sqlite3_column_text(stmt_.get(), idx);
    if (p == nullptr)
        return "";
    return std::string(reinterpret_cast<const char*>(p),
                       static_cast<size_t>(sqlite3_column_bytes(stmt_.get(), idx)));
}

bool Statement::column_is_null(int idx) const
{
    return sqlite3_column_type(stmt_.get(), idx) == SQLITE_NULL;
}

static Statement step_single_row(Connection& conn, const char* sql)
{
    Statement stmt(conn, sql);
    if (!stmt.step())
        throw std::runtime_error(std::string("query returned no row: ") + sql);
    return stmt;
}

int query_int(Connection& conn, const char* sql)
{
    return step_single_row(conn, sql).column_int(0);
}

std::string query_text(Connection& conn, const char* sql)
{
    return step_single_row(conn, sql).column_text(0);
}
