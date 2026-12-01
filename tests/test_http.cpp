#include "doctest/doctest.h"
#include "http/server.hpp"
#include "test_helpers.hpp"

#include <thread>

// Starts the real Server on a free port for the lifetime of the object.
class RunningServer
{
public:
    explicit RunningServer(const AppContext& ctx) : server_(ctx)
    {
        port_ = server_.bind_to_any_port("127.0.0.1");
        REQUIRE(port_ > 0);
        thread_ = std::thread([this] { server_.listen(); });
    }
    ~RunningServer()
    {
        server_.stop();
        thread_.join();
    }
    httplib::Client client() const
    {
        return httplib::Client("127.0.0.1", port_);
    }

private:
    Server server_;
    int port_ = -1;
    std::thread thread_;
};

TEST_CASE("HTTP API end to end")
{
    Database db(":memory:");
    init_test_schema(db);
    AppConfig cfg;
    cfg.web_dir = "/nonexistent";
    AppContext ctx{cfg, db};
    RunningServer srv(ctx);
    auto cli = srv.client();

    SUBCASE("health")
    {
        auto res = cli.Get("/api/health");
        REQUIRE(res);
        CHECK(res->status == 200);
        CHECK(nlohmann::json::parse(res->body)["checks"]["database"] == "ok");
    }

    SUBCASE("dashboard")
    {
        auto res = cli.Get("/api/dashboard");
        REQUIRE(res);
        CHECK(res->status == 200);
        CHECK(nlohmann::json::parse(res->body)["stats"]["hosts"] == 0);
    }

    SUBCASE("database error becomes a JSON 500")
    {
        db.connect().exec("DROP TABLE hosts;");
        auto res = cli.Get("/api/dashboard");
        REQUIRE(res);
        CHECK(res->status == 500);
        CHECK(nlohmann::json::parse(res->body)["type"] == "internal_error");
    }

    SUBCASE("unknown API path is a JSON 404")
    {
        auto res = cli.Get("/api/nope");
        REQUIRE(res);
        CHECK(res->status == 404);
        CHECK(nlohmann::json::parse(res->body)["type"] == "not_found");
    }
}
