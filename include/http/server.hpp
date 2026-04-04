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
    httplib::Server svr;
    AppContext& ctx;
    DashboardService dashboard_svc;
    HealthService health_svc;

public:
    Server(AppContext& ctx);
    bool bind(const std::string& host, int port);
    bool listen();
    void stop();
};

#endif