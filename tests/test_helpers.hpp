#ifndef TESTS_TEST_HELPERS_HPP
#define TESTS_TEST_HELPERS_HPP

#include "db/database.hpp"
#include "db/schema.hpp"
#include "util/logger.hpp"
#include <filesystem>
#include <fstream>
#include <string>

// In-memory database with the application schema.
inline void init_test_schema(Database& db)
{
    set_log_level(LogLevel::ERROR); // keep test output readable
    Connection conn = db.connect();
    init_schema(conn);
}

// Temporary directory that is removed again at the end of the scope.
class TempDir
{
public:
    explicit TempDir(const std::string& name) : path_(std::filesystem::temp_directory_path() / name)
    {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }
    ~TempDir()
    {
        std::filesystem::remove_all(path_);
    }

    const std::filesystem::path& path() const
    {
        return path_;
    }

    std::string write(const std::string& file, const std::string& content) const
    {
        std::filesystem::path p = path_ / file;
        std::ofstream(p) << content;
        return p.string();
    }

private:
    std::filesystem::path path_;
};

#endif
