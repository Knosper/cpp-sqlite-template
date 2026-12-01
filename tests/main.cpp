#define DOCTEST_CONFIG_IMPLEMENT
#include "doctest/doctest.h"
#include "util/logger.hpp"

int main(int argc, char** argv)
{
    // Several tests trigger warnings on purpose (unknown config key, missing
    // config file).  Only errors are printed so the test output stays readable.
    set_log_level(LogLevel::ERROR);
    return doctest::Context(argc, argv).run();
}
