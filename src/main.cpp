#include "platform.hpp"
#include <iostream>
#include "cxxopts/cxxopts.hpp"
#include "http/server.hpp"
#include "db/database.hpp"
#include "db/schema.hpp"
#include "app/app_context.hpp"
#include "app/config.hpp"
#include "app/paths.hpp"
#include "app/shutdown_controller.hpp"
#include "util/logger.hpp"
#include "util/path_utils.hpp"

// Returns false if the caller should exit with 0 (e.g. --help printed).
// Throws on parse error.  Sets config_path on success.
static bool parse_cli(int argc, char* argv[], std::string& config_path)
{
    const std::string default_config = join_path(get_executable_dir(), "conf.ini");

    cxxopts::Options options("lsm", "LSM Server");
    options.add_options()("c,config", "Path to config file",
                          cxxopts::value<std::string>()->default_value(default_config))(
        "h,help", "Show help");

    auto result = options.parse(argc, argv);

    if (result.count("help"))
    {
        std::cout << options.help() << std::endl;
        return false;
    }

    config_path = result["config"].as<std::string>();
    return true;
}

static void init_logging(const AppConfig& config)
{
    set_log_level(parse_log_level(config.log_level));
    if (!config.log_file.empty())
        enable_file_logging(config.log_file);
}

// Returns 0 on clean shutdown, 1 on error.
static int run_server(Server& server, const AppConfig& config, ShutdownController& shutdown)
{
    if (!server.bind(config.host, config.port))
    {
        log_error("Failed to start server on " + config.host + ":" +
                  std::to_string(config.port));
        return 1;
    }

    log_info("Server running on http://" + config.host + ":" +
             std::to_string(config.port));

    std::thread watcher = shutdown.start_watcher(server);

    bool ok = server.listen();
    shutdown.request();
    watcher.join();

    if (!ok)
    {
        log_error("Server stopped unexpectedly on " + config.host + ":" +
                  std::to_string(config.port));
        return 1;
    }

    log_info("Server stopped. Shutting down.");
    return 0;
}

int main(int argc, char* argv[])
{
    try
    {
        std::string config_path;
        if (!parse_cli(argc, argv, config_path))
            return 0;

        log_info("Starting LSM server");
        log_info("Using config: " + config_path);
        AppConfig config = load_config(config_path);

        init_logging(config);
        Database db(config.db_path);
        init_schema(db);
        AppContext ctx{config, db};
        Server server(ctx);
        ShutdownController shutdown;
        shutdown.setup();

        return run_server(server, config, shutdown);
    }
    catch (const std::exception& e)
    {
        log_error(e.what());
        return 1;
    }
}