#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

#include "util/logger.hpp"
#include <string>

struct AppConfig
{
    std::string host      = "127.0.0.1";
    int         port      = 8080;
    std::string db_path;   // absolute after load_config()
    std::string web_dir;   // absolute after load_config()
    LogLevel    log_level = LogLevel::INFO;
    std::string log_file;  // empty = no file logging
};

// Loads the config file at path.  Missing file -> defaults (paths relative to
// the executable).  Relative paths inside the file are resolved against the
// directory of the config file.  Throws std::runtime_error on invalid values.
AppConfig load_config(const std::string& path);

#endif
