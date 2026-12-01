#ifndef APP_PATHS_HPP
#define APP_PATHS_HPP

#include <filesystem>

// Directory that contains the running executable ("." if unknown).
std::filesystem::path get_executable_dir();

#endif
