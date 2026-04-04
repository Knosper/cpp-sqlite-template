#include "app/shutdown_controller.hpp"

#include <chrono>
#include "http/server.hpp"
#include "util/logger.hpp"

volatile sig_atomic_t ShutdownController::s_requested = 0;

#ifdef _WIN32
BOOL WINAPI ShutdownController::console_ctrl_handler(DWORD ctrl_type)
{
    if (ctrl_type == CTRL_C_EVENT || ctrl_type == CTRL_BREAK_EVENT ||
        ctrl_type == CTRL_CLOSE_EVENT || ctrl_type == CTRL_SHUTDOWN_EVENT)
    {
        s_requested = 1;
        return TRUE;
    }
    return FALSE;
}
#else
void ShutdownController::signal_handler(int /*sig*/)
{
    s_requested = 1;
}
#endif

void ShutdownController::setup()
{
    s_requested = 0;
#ifdef _WIN32
    SetConsoleCtrlHandler(console_ctrl_handler, TRUE);
#else
    std::signal(SIGINT,  signal_handler);
    std::signal(SIGTERM, signal_handler);
#endif
}

std::thread ShutdownController::start_watcher(Server& server)
{
    return std::thread([&server]()
    {
        while (!s_requested)
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        log_info("Shutdown signal received, stopping server...");
        server.stop();
    });
}

void ShutdownController::request()
{
    s_requested = 1;
}
