#ifndef HTTP_ROUTES_HPP
#define HTTP_ROUTES_HPP

#include "platform.hpp"
#include "httplib/httplib.h"
#include "app/app_context.hpp"
#include "service/dashboard_service.hpp"
#include "service/health_service.hpp"

void register_routes(httplib::Server& svr, const AppContext& ctx,
                     DashboardService& dashboard_svc, HealthService& health_svc);

#endif
