#ifndef SHUTDOWN_CONTROLLER_HPP
#define SHUTDOWN_CONTROLLER_HPP

#include "platform.hpp"
#include <csignal>
#include <thread>
#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#endif

class Server;

// Encapsulates shutdown state and OS signal handling.
//
// The internal flag is a static class member (signal-safe volatile sig_atomic_t)
// because POSIX signal handlers must only touch async-signal-safe storage, and
// OS signal handlers are process-wide singletons.  Consequently only one
// ShutdownController instance should be created per process.
class ShutdownController
{
public:
    // Register OS signal handlers (SIGINT/SIGTERM on POSIX, SetConsoleCtrlHandler on Windows).
    void setup();

    // Start a background thread that waits for the shutdown flag and then stops the server.
    // The caller MUST join the returned thread before `server` is destroyed.
    std::thread start_watcher(Server& server);

    // Programmatically request shutdown (e.g. after server.listen() returns on its own).
    void request();

private:
    static volatile sig_atomic_t s_requested;

#ifdef _WIN32
    static BOOL WINAPI console_ctrl_handler(DWORD ctrl_type);
#else
    static void signal_handler(int sig);
#endif
};

#endif
