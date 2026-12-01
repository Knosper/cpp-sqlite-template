#include "http/server.hpp"
#include "http/routes.hpp"

Server::Server(const AppContext& ctx) : dashboard_svc(ctx.db), health_svc(ctx.db)
{
    register_routes(svr, ctx, dashboard_svc, health_svc);
}

bool Server::bind(const std::string& host, int port)
{
    return svr.bind_to_port(host, port);
}

int Server::bind_to_any_port(const std::string& host)
{
    return svr.bind_to_any_port(host);
}

bool Server::listen()
{
    return svr.listen_after_bind();
}

void Server::stop()
{
    svr.stop();
}