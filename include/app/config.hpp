#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

#include <string>

struct AppConfig
{
    std::string host;
    int port;
    std::string db_path;
    std::string web_dir;
    std::string log_level;
    std::string log_file;
};

AppConfig make_default_config();
AppConfig load_config(const std::string& path);

#endif