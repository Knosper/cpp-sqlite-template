#include "util/path_utils.hpp"

#include <cctype>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <limits.h>
#endif

std::string join_path(const std::string& a, const std::string& b)
{
    if (a.empty())
        return b;
    if (b.empty())
        return a;

    if (a.back() == '/' || a.back() == '\\')
        return a + b;

    return a + '/' + b;
}

bool is_absolute_path(const std::string& p)
{
    if (p.empty())
        return false;
#ifdef _WIN32
    // e.g. C:\... or C:/...
    if (p.size() >= 3 && std::isalpha((unsigned char)p[0]) && p[1] == ':' && (p[2] == '\\' || p[2] == '/'))
        return true;
    // UNC paths \\server\share
    if (p.size() >= 2 && p[0] == '\\' && p[1] == '\\')
        return true;
    return false;
#else
    return p[0] == '/';
#endif
}

std::string dir_of(const std::string& file_path)
{
    std::string::size_type pos = file_path.find_last_of("/\\");
    if (pos == std::string::npos)
        return ".";
    return file_path.substr(0, pos);
}

std::string resolve_path(const std::string& base_dir, const std::string& p)
{
    if (is_absolute_path(p))
        return p;
    return join_path(base_dir, p);
}

std::string to_absolute_path(const std::string& p)
{
    if (is_absolute_path(p))
        return p;
#ifdef _WIN32
    char buf[MAX_PATH];
    DWORD result = GetFullPathNameA(p.c_str(), MAX_PATH, buf, nullptr);
    if (result == 0 || result >= MAX_PATH)
        return p;
    return buf;
#else
    char buf[PATH_MAX];
    if (getcwd(buf, sizeof(buf)) == nullptr)
        return p;
    return join_path(buf, p);
#endif
}