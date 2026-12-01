#include "platform.hpp"
#include "app/paths.hpp"

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <limits.h>
#endif

namespace fs = std::filesystem;

static fs::path executable_path()
{
#ifdef _WIN32
    wchar_t buf[MAX_PATH];
    DWORD   len = GetModuleFileNameW(NULL, buf, MAX_PATH);
    if (len == 0 || len == MAX_PATH)
        return {};
    return fs::path(std::wstring(buf, len));
#elif defined(__APPLE__)
    char     buf[PATH_MAX];
    uint32_t size = sizeof(buf);
    if (_NSGetExecutablePath(buf, &size) != 0)
        return {};
    return fs::path(buf);
#else
    std::error_code ec;
    return fs::read_symlink("/proc/self/exe", ec);
#endif
}

fs::path get_executable_dir()
{
    std::error_code ec;
    fs::path exe = fs::canonical(executable_path(), ec);
    if (ec || exe.empty())
        return ".";
    return exe.parent_path();
}
