#include "util/logger.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>

static LogLevel      g_log_level = LogLevel::INFO;
static std::ofstream g_log_file;
static std::mutex    g_log_mutex;

static std::string current_timestamp()
{
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf;
#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

static const char* level_tag(LogLevel level)
{
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO";
        case LogLevel::WARN:  return "WARN";
        case LogLevel::ERROR: return "ERROR";
    }
    return "INFO";
}

static void write_log(LogLevel level, const std::string& message)
{
    std::lock_guard<std::mutex> lock(g_log_mutex);

    if (level < g_log_level)
        return;

    std::string line = current_timestamp()
                     + " [" + level_tag(level) + "] "
                     + message;

    if (level == LogLevel::ERROR || level == LogLevel::WARN)
        std::cerr << line << "\n";
    else
        std::cout << line << "\n";

    if (g_log_file.is_open()) {
        g_log_file << line << "\n";
        g_log_file.flush();
    }
}

void set_log_level(LogLevel level)
{
    std::lock_guard<std::mutex> lock(g_log_mutex);
    g_log_level = level;
}

void enable_file_logging(const std::string& path)
{
    std::lock_guard<std::mutex> lock(g_log_mutex);
    g_log_file.open(path, std::ios::app);
    if (!g_log_file.is_open())
        std::cerr << "logger: failed to open log file: " << path << "\n";
}

std::optional<LogLevel> parse_log_level(const std::string& value)
{
    std::string lower = value;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    if (lower == "debug") return LogLevel::DEBUG;
    if (lower == "info")  return LogLevel::INFO;
    if (lower == "warn")  return LogLevel::WARN;
    if (lower == "error") return LogLevel::ERROR;
    return std::nullopt;
}

void log_debug(const std::string& message) { write_log(LogLevel::DEBUG, message); }
void log_info(const std::string& message)  { write_log(LogLevel::INFO,  message); }
void log_warn(const std::string& message)  { write_log(LogLevel::WARN,  message); }
void log_error(const std::string& message) { write_log(LogLevel::ERROR, message); }
