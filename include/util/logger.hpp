#ifndef UTIL_LOGGER_HPP
#define UTIL_LOGGER_HPP

#include <optional>
#include <string>

enum class LogLevel
{
    DEBUG,
    INFO,
    WARN,
    ERROR
};

void set_log_level(LogLevel level);
void enable_file_logging(const std::string& path);
// Parses "debug", "info", "warn" or "error" (case-insensitive).
std::optional<LogLevel> parse_log_level(const std::string& value);

void log_debug(const std::string& message);
void log_info(const std::string& message);
void log_warn(const std::string& message);
void log_error(const std::string& message);

#endif
