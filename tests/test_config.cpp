#include "doctest/doctest.h"
#include "app/config.hpp"
#include "test_helpers.hpp"

namespace fs = std::filesystem;

TEST_CASE("load_config resolves relative paths against the config directory")
{
    TempDir dir("cpp_sqlite_template_config");
    std::string path = dir.write("conf.ini", "host=0.0.0.0\n"
                                             "port=9000\n"
                                             "db_path=./data/app.db\n"
                                             "web_dir=web\n"
                                             "log_level=WARN\n"
                                             "# comment\n");
    AppConfig cfg = load_config(path);
    CHECK(cfg.host == "0.0.0.0");
    CHECK(cfg.port == 9000);
    CHECK(fs::path(cfg.db_path) == (dir.path() / "data" / "app.db").lexically_normal());
    CHECK(fs::path(cfg.web_dir) == (dir.path() / "web").lexically_normal());
    CHECK(cfg.log_level == LogLevel::WARN);
    CHECK(cfg.log_file.empty());
}

TEST_CASE("load_config rejects invalid values")
{
    TempDir dir("cpp_sqlite_template_config_bad");
    CHECK_THROWS(load_config(dir.write("a.ini", "port=abc\n")));
    CHECK_THROWS(load_config(dir.write("b.ini", "port=70000\n")));
    CHECK_THROWS(load_config(dir.write("c.ini", "log_level=verbose\n")));
    CHECK_THROWS(load_config(dir.write("d.ini", "no equals sign\n")));
    CHECK_NOTHROW(load_config(dir.write("e.ini", "unknown_key=1\n"))); // warning only
}

TEST_CASE("load_config falls back to defaults when the file is missing")
{
    AppConfig cfg = load_config("/nonexistent/conf.ini");
    CHECK(cfg.host == "127.0.0.1");
    CHECK(cfg.port == 8080);
    CHECK(fs::path(cfg.db_path).is_absolute());
}
