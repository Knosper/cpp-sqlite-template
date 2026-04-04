#include "http/routes.hpp"
#include "http/api_handler.hpp"
#include "http/static_files.hpp"
#include "http/http_status.hpp"
#include "http/responses.hpp"
#include "util/path_utils.hpp"

static void handle_health_request(httplib::Response& res, HealthService& service)
{
    handle_api_request(res, "GET /api/health",
                       [&service]() { return service.get_health_json(); });
}

static void handle_dashboard_request(httplib::Response& res, DashboardService& service)
{
    handle_api_request(res, "GET /api/dashboard",
                       [&service]() { return service.get_dashboard_json(); });
}

// NOTE: All lambdas below capture services and context by reference.
// They are safe because Server owns these objects and outlives all requests.
static void register_api_routes(httplib::Server& svr, DashboardService& dashboard_svc,
                                HealthService& health_svc)
{
    svr.Get("/api/health", [&health_svc](const httplib::Request&, httplib::Response& res)
            { handle_health_request(res, health_svc); });

    svr.Get("/api/dashboard", [&dashboard_svc](const httplib::Request&, httplib::Response& res)
            { handle_dashboard_request(res, dashboard_svc); });
}

static void register_error_handlers(httplib::Server& svr)
{
    svr.set_error_handler(
        [](const httplib::Request& req, httplib::Response& res)
        {
            if (res.status == http_status::not_found && res.body.empty() &&
                (req.path == "/api" ||
                 (req.path.size() >= 5 && req.path.compare(0, 5, "/api/") == 0)))
            {
                set_json_error(res, http_status::not_found, "not_found", "API endpoint not found");
            }
        });
}

// Normalises backslashes to forward slashes for uniform separator handling.
static std::string normalise_separators(const std::string& path)
{
    std::string result = path;
    for (std::string::size_type i = 0; i < result.size(); ++i)
    {
        if (result[i] == '\\')
            result[i] = '/';
    }
    return result;
}

// Returns true if 'path' contains a ".." path segment (directory traversal attempt).
// The path must already have separators normalised to '/'.
static bool has_path_traversal(const std::string& path)
{
    if (path == "..")
        return true;
    if (path.size() >= 3 && path.rfind("../", 0) == 0)
        return true;
    if (path.find("/../") != std::string::npos)
        return true;
    if (path.size() >= 3 && path.compare(path.size() - 3, 3, "/..") == 0)
        return true;
    return false;
}

// Returns true if 'path' refers to the API namespace ("/api" or "/api/...").
static bool is_api_path(const std::string& path)
{
    return path == "api" || (path.size() >= 4 && path.compare(0, 4, "api/") == 0);
}

static void register_static_routes(httplib::Server& svr, AppContext& ctx)
{
    svr.Get("/", [&ctx](const httplib::Request&, httplib::Response& res)
            { serve_static_file(res, join_path(ctx.config.web_dir, "index.html"), "text/html"); });
    svr.Get("/(.+)",
            [&ctx](const httplib::Request& req, httplib::Response& res)
            {
                std::string rel_path = normalise_separators(req.matches[1].str());
                if (is_api_path(rel_path))
                {
                    set_json_error(res, http_status::not_found, "not_found",
                                   "API endpoint not found");
                    return;
                }
                if (has_path_traversal(rel_path))
                {
                    res.status = 400;
                    res.set_content("Bad Request", "text/plain");
                    return;
                }
                std::string full_path = join_path(ctx.config.web_dir, rel_path);
                serve_static_file(res, full_path, get_mime_type(rel_path));
            });
}

void register_routes(httplib::Server& svr, AppContext& ctx, DashboardService& dashboard_svc,
                     HealthService& health_svc)
{
    register_api_routes(svr, dashboard_svc, health_svc);
    register_error_handlers(svr);
    register_static_routes(svr, ctx);
}
