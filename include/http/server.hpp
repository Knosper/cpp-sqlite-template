#ifndef SERVER_HPP
#define SERVER_HPP

#include "platform.hpp"
#include "httplib/httplib.h"
#include "app/app_context.hpp"
#include "service/dashboard_service.hpp"
#include "service/health_service.hpp"

class Server
{
private:
    httplib::Server  svr;
    DashboardService dashboard_svc;
    HealthService    health_svc;

public:
    explicit Server(const AppContext& ctx);
    bool bind(const std::string& host, int port);
    // Binds to a free port chosen by the OS and returns it (-1 on failure).
    int  bind_to_any_port(const std::string& host);
    bool listen();
    void stop();
};

#endif
