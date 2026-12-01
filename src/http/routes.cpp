#include "http/routes.hpp"
#include "http/http_status.hpp"
#include "http/responses.hpp"
#include "util/logger.hpp"

#include <exception>
#include <nlohmann/json.hpp>

// Returns true if 'path' refers to the API namespace ("/api" or "/api/...").
static bool is_api_path(const std::string& path)
{
    return path == "/api" || path.compare(0, 5, "/api/") == 0;
}

static std::string health_to_json(const HealthResult& health)
{
    nlohmann::json j;
    j["status"]  = to_string(health.app_status);
    j["checks"]  = {{"database", to_string(health.database_status)},
                    {"feature", to_string(health.feature_status)}};
    j["message"] = health.message;
    return j.dump();
}

// NOTE: The lambdas below capture the services by reference.
// They are safe because Server owns these objects and outlives all requests.
static void register_api_routes(httplib::Server& svr, DashboardService& dashboard_svc,
                                HealthService& health_svc)
{
    svr.Get("/api/health", [&health_svc](const httplib::Request&, httplib::Response& res)
            { set_json_response(res, http_status::OK, health_to_json(health_svc.check())); });

    svr.Get("/api/dashboard", [&dashboard_svc](const httplib::Request&, httplib::Response& res)
            { set_json_response(res, http_status::OK, dashboard_svc.get_dashboard().dump()); });
}

// Every handler exception is logged as "<METHOD> <path> failed: <what>" and
// answered with a generic JSON 500, so routes need no try/catch of their own.
static void register_error_handlers(httplib::Server& svr)
{
    svr.set_exception_handler(
        [](const httplib::Request& req, httplib::Response& res, std::exception_ptr ep)
        {
            std::string what = "unknown exception";
            try
            {
                std::rethrow_exception(ep);
            }
            catch (const std::exception& e)
            {
                what = e.what();
            }
            catch (...)
            {
            }
            log_error(req.method + " " + req.path + " failed: " + what);
            set_json_error(res, http_status::INTERNAL_SERVER_ERROR, "internal_error",
                           "An unexpected error occurred");
        });

    svr.set_error_handler(
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (res.status != http_status::NOT_FOUND || !res.body.empty())
                return;
            if (is_api_path(req.path))
                set_json_error(res, http_status::NOT_FOUND, "not_found", "API endpoint not found");
            else
                res.set_content("File not found", "text/plain");
        });
}

// Static files (including "/" -> index.html, MIME types and path-traversal
// rejection) are served by cpp-httplib's mount point.
static void register_static_routes(httplib::Server& svr, const std::string& web_dir)
{
    if (!svr.set_mount_point("/", web_dir))
        log_warn("Web directory not found: " + web_dir + " - static files disabled");
}

void register_routes(httplib::Server& svr, const AppContext& ctx, DashboardService& dashboard_svc,
                     HealthService& health_svc)
{
    register_api_routes(svr, dashboard_svc, health_svc);
    register_error_handlers(svr);
    register_static_routes(svr, ctx.config.web_dir);
}
