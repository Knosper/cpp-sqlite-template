#ifndef HTTP_HTTP_STATUS_HPP
#define HTTP_HTTP_STATUS_HPP

namespace http_status
{
    constexpr int ok = 200;
    constexpr int bad_request = 400;
    constexpr int not_found = 404;
    constexpr int internal_server_error = 500;
} // namespace http_status

#endif
