#include "app/config.hpp"
#include "app/paths.hpp"
#include "util/logger.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

// Resolves p against base_dir unless it is already absolute.
static std::string resolve_path(const fs::path& base_dir, const std::string& p)
{
    fs::path path(p);
    if (path.is_relative())
        path = base_dir / path;
    return path.lexically_normal().string();
}

static std::string trim(const std::string& s)
{
    const std::string ws = " \t\r\n";
    size_t start = s.find_first_not_of(ws);
    if (start == std::string::npos)
        return "";
    size_t end = s.find_last_not_of(ws);
    return s.substr(start, end - start + 1);
}

static std::runtime_error config_error(int line_num, const std::string& msg)
{
    return std::runtime_error("Config parse error on line " + std::to_string(line_num) + ": " +
                              msg);
}

// Parses and validates a port number string; throws on invalid input.
static int parse_port(const std::string& value, int line_num)
{
    int p = 0;
    try
    {
        p = std::stoi(value);
    }
    catch (const std::invalid_argument&)
    {
        throw config_error(line_num, "invalid port value");
    }
    catch (const std::out_of_range&)
    {
        p = 0; // reported as out of range below
    }
    if (p < 1 || p > 65535)
        throw config_error(line_num, "port out of range (1-65535)");
    return p;
}

// Splits a non-comment config line into key and value; throws on malformed input.
static void parse_line(const std::string& line, int line_num,
                       std::string& key, std::string& value)
{
    size_t eq = line.find('=');
    if (eq == std::string::npos)
        throw config_error(line_num, "missing '='");

    key   = trim(line.substr(0, eq));
    value = trim(line.substr(eq + 1));

    if (key.empty())
        throw config_error(line_num, "empty key");
}

// Applies a single key/value pair to the config struct.
static LogLevel parse_level(const std::string& value, int line_num)
{
    std::optional<LogLevel> level = parse_log_level(value);
    if (!level)
        throw config_error(line_num, "invalid log_level '" + value + "' (debug|info|warn|error)");
    return *level;
}

static void apply_config_value(AppConfig& cfg, const fs::path& config_dir,
                               const std::string& key, const std::string& value,
                               int line_num)
{
    if (key == "host")
        cfg.host = value;
    else if (key == "port")
        cfg.port = parse_port(value, line_num);
    else if (key == "db_path")
    {
        if (!value.empty())
            cfg.db_path = resolve_path(config_dir, value);
    }
    else if (key == "web_dir")
    {
        if (!value.empty())
            cfg.web_dir = resolve_path(config_dir, value);
    }
    else if (key == "log_level")
        cfg.log_level = parse_level(value, line_num);
    else if (key == "log_file")
    {
        if (!value.empty())
            cfg.log_file = resolve_path(config_dir, value);
        else
            cfg.log_file.clear();
    }
    else
        log_warn("Config line " + std::to_string(line_num) + ": unknown key '" + key +
                 "' ignored");
}

static AppConfig make_default_config()
{
    AppConfig cfg;
    fs::path  base = get_executable_dir();
    cfg.db_path    = (base / "app.db").string();
    cfg.web_dir    = (base / "resources" / "web").string();
    return cfg;
}

static void parse_config_file(std::ifstream& file, const fs::path& config_dir, AppConfig& cfg)
{
    std::string line;
    int line_num = 0;
    while (std::getline(file, line))
    {
        ++line_num;
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';')
            continue;

        std::string key;
        std::string value;
        parse_line(line, line_num, key, value);
        apply_config_value(cfg, config_dir, key, value, line_num);
    }
}

AppConfig load_config(const std::string& path)
{
    AppConfig cfg = make_default_config();

    std::ifstream file(path);
    if (!file.is_open())
    {
        log_warn("Config file not found: " + path + " - using defaults");
        return cfg;
    }

    // Resolve the config path to absolute so that relative sub-paths inside
    // the config file are always anchored to the config file's directory,
    // never to the current working directory at request time.
    parse_config_file(file, fs::absolute(path).parent_path(), cfg);
    return cfg;
}