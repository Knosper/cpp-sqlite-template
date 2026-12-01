#include "doctest/doctest.h"
#include "db/statement.hpp"
#include "service/dashboard_service.hpp"
#include "service/health_service.hpp"
#include "test_helpers.hpp"

#include <thread>
#include <vector>

static void seed(Database& db)
{
    Connection conn = db.connect();
    conn.exec("INSERT INTO hosts (id, ip, name) VALUES (1, '10.0.0.1', 'gw');"
              "INSERT INTO ports (host_id, port, service) VALUES (1, 22, 'ssh'), (1, 80, 'http'),"
              "  (1, 8080, 'http');"
              "INSERT INTO data (target, status, created_at) VALUES ('t1', 'ok', '2026-01-01');");
}

TEST_CASE("DashboardService returns stats and rows")
{
    Database db(":memory:");
    init_test_schema(db);
    seed(db);

    nlohmann::json j = DashboardService(db).get_dashboard();
    CHECK(j["stats"]["hosts"] == 1);
    CHECK(j["stats"]["ports"] == 3);
    CHECK(j["stats"]["services"] == 2);
    CHECK(j["stats"]["lastData"] == "2026-01-01");
    CHECK(j["ports"].size() == 3);
    CHECK(j["ports"][0]["host"] == "10.0.0.1");
    CHECK(j["data"][0]["target"] == "t1");
}

TEST_CASE("DashboardService works on an empty database")
{
    Database db(":memory:");
    init_test_schema(db);

    nlohmann::json j = DashboardService(db).get_dashboard();
    CHECK(j["stats"]["lastData"] == "");
    CHECK(j["hosts"].empty());
}

TEST_CASE("DashboardService propagates database errors and releases the lock")
{
    Database db(":memory:");
    init_test_schema(db);
    db.connect().exec("DROP TABLE ports;");

    DashboardService svc(db);
    CHECK_THROWS_AS(svc.get_dashboard(), DbError);

    // The lock and the transaction must be released after the exception.
    Connection conn = db.connect();
    CHECK(sqlite3_get_autocommit(conn.handle()) != 0);
}

TEST_CASE("HealthService reports database OK and missing feature")
{
    Database db(":memory:");
    HealthResult r = HealthService(db).check();
    CHECK(r.database_status == HealthCheckStatus::OK);
    CHECK(r.feature_status == HealthCheckStatus::MISSING);
    CHECK(r.app_status == AppStatus::DEGRADED);
}

TEST_CASE("services can be used from many threads at once")
{
    TempDir dir("cpp_sqlite_template_threads");
    Database db((dir.path() / "t.db").string());
    init_test_schema(db);
    seed(db);

    DashboardService dashboard(db);
    HealthService health(db);
    std::vector<std::thread> threads;
    std::vector<int> ok(8, 0);
    for (size_t t = 0; t < ok.size(); ++t)
        threads.emplace_back(
            [&, t]
            {
                for (int i = 0; i < 25; ++i)
                {
                    if (dashboard.get_dashboard()["stats"]["ports"] == 3 &&
                        health.check().database_status == HealthCheckStatus::OK)
                        ++ok[t];
                }
            });
    for (auto& th : threads)
        th.join();
    for (int n : ok)
        CHECK(n == 25);
}
