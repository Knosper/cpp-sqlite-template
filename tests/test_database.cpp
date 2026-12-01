#include "doctest/doctest.h"
#include "db/statement.hpp"
#include "test_helpers.hpp"

TEST_CASE("Statement binds parameters and reads rows")
{
    Database db(":memory:");
    init_test_schema(db);
    Connection conn = db.connect();

    Statement insert(conn, "INSERT INTO hosts (ip, name) VALUES (?, ?);");
    insert.bind(1, std::string("10.0.0.1"));
    insert.bind_null(2);
    CHECK_FALSE(insert.step());

    Statement select(conn, "SELECT ip, name FROM hosts;");
    REQUIRE(select.step());
    CHECK(select.column_text(0) == "10.0.0.1");
    CHECK(select.column_is_null(1));
    CHECK(select.column_text(1).empty());
    CHECK_FALSE(select.step());
}

TEST_CASE("Statement::reset allows re-running with new bindings")
{
    Database db(":memory:");
    init_test_schema(db);
    Connection conn = db.connect();

    Statement insert(conn, "INSERT INTO ports (port) VALUES (?);");
    for (int port : {22, 80, 443})
    {
        insert.bind(1, port);
        insert.step();
        insert.reset();
    }
    CHECK(query_int(conn, "SELECT SUM(port) FROM ports;") == 545);
}

TEST_CASE("SQL errors are thrown as DbError with the SQLite message")
{
    Database db(":memory:");
    Connection conn = db.connect();

    try
    {
        Statement stmt(conn, "SELECT * FROM missing_table;");
        FAIL("expected DbError");
    }
    catch (const DbError& e)
    {
        CHECK(std::string(e.what()).find("no such table: missing_table") != std::string::npos);
        CHECK(e.code() == SQLITE_ERROR);
    }

    CHECK_THROWS_AS(conn.exec("NOT SQL;"), DbError);
}

TEST_CASE("step() errors are thrown, e.g. constraint violations")
{
    Database db(":memory:");
    init_test_schema(db);
    Connection conn = db.connect();

    // foreign_keys is ON, so a port must reference an existing host.
    Statement insert(conn, "INSERT INTO ports (host_id, port) VALUES (42, 80);");
    CHECK_THROWS_AS(insert.step(), DbError);
}

TEST_CASE("query helpers")
{
    Database db(":memory:");
    Connection conn = db.connect();

    CHECK(query_int(conn, "SELECT 7;") == 7);
    CHECK(query_text(conn, "SELECT 'abc';") == "abc");
    CHECK_THROWS(query_int(conn, "SELECT 1 WHERE 0;")); // no row
}

TEST_CASE("Database pragmas are applied")
{
    Database db(":memory:");
    Connection conn = db.connect();
    CHECK(query_int(conn, "PRAGMA foreign_keys;") == 1);
}

TEST_CASE("opening an invalid path throws DbError")
{
    CHECK_THROWS_AS(Database("/nonexistent-dir/sub/app.db"), DbError);
}
