#include "app/config.hpp"
#include "app/paths.hpp"
#include "util/logger.hpp"
#include "util/path_utils.hpp"

#include <cctype>
#include <fstream>
#include <stdexcept>
#include <string>

static std::string trim(const std::string& s)
{
    const std::string ws = " \t\r\n";
    size_t start = s.find_first_not_of(ws);
    if (start == std::string::npos)
        return "";
    size_t end = s.find_last_not_of(ws);
    return s.substr(start, end - start + 1);
}

// Parses and validates a port number string; throws on invalid input.
static int parse_port(const std::string& value, int line_num)
{
    try
    {
        int p = std::stoi(value);
        if (p < 1 || p > 65535)
            throw std::runtime_error("Config parse error on line " +
                                     std::to_string(line_num) + ": port out of range (1-65535)");
        return p;
    }
    catch (const std::invalid_argument&)
    {
        throw std::runtime_error("Config parse error on line " +
                                 std::to_string(line_num) + ": invalid port value");
    }
    catch (const std::out_of_range&)
    {
        throw std::runtime_error("Config parse error on line " +
                                 std::to_string(line_num) + ": port out of range (1-65535)");
    }
}

// Splits a non-comment config line into key and value; throws on malformed input.
static void parse_line(const std::string& line, int line_num,
                       std::string& key, std::string& value)
{
    size_t eq = line.find('=');
    if (eq == std::string::npos)
        throw std::runtime_error("Config parse error on line " +
                                 std::to_string(line_num) + ": missing '='");

    key   = trim(line.substr(0, eq));
    value = trim(line.substr(eq + 1));

    if (key.empty())
        throw std::runtime_error("Config parse error on line " +
                                 std::to_string(line_num) + ": empty key");
}

// Applies a single key/value pair to the config struct.
static void apply_config_value(AppConfig& cfg, const std::string& config_dir,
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
        cfg.log_level = value;
    else if (key == "log_file")
    {
        if (!value.empty())
            cfg.log_file = resolve_path(config_dir, value);
        else
            cfg.log_file.clear();
    }
}

AppConfig make_default_config()
{
    AppConfig cfg;
    cfg.host      = "127.0.0.1";
    cfg.port      = 8080;
    std::string base = get_executable_dir();
    cfg.db_path   = join_path(base, "lsm.db");
    cfg.web_dir   = join_path(base, "resources/web");
    cfg.log_level = "info";
    cfg.log_file  = "";
    return cfg;
}

static void parse_config_file(std::ifstream& file, const std::string& config_dir, AppConfig& cfg)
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
    parse_config_file(file, dir_of(to_absolute_path(path)), cfg);
    return cfg;
}