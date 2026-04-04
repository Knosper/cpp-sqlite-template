#include "http/server.hpp"
#include "http/routes.hpp"

Server::Server(AppContext& ctx) : ctx(ctx), dashboard_svc(ctx.db), health_svc(ctx.db)
{
    register_routes(svr, ctx, dashboard_svc, health_svc);
}

bool Server::bind(const std::string& host, int port)
{
    return svr.bind_to_port(host, port);
}

bool Server::listen()
{
    return svr.listen_after_bind();
}

void Server::stop()
{
    svr.stop();
}