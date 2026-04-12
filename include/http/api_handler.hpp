#ifndef HTTP_API_HANDLER_HPP
#define HTTP_API_HANDLER_HPP

#include "platform.hpp"
#include "httplib/httplib.h"
#include "http/http_status.hpp"
#include "http/responses.hpp"
#include "util/logger.hpp"
#include <stdexcept>
#include <string>

// Executes handler logic inside a uniform try/catch block.
// On success the JSON string returned by handler() is sent with HTTP 200.
// On failure the exception is logged as "<route> failed: <what>" and a
// generic HTTP 500 JSON error response is returned.
template <typename Handler>
void handle_api_request(httplib::Response& res, const std::string& route, Handler handler)
{
    try
    {
        set_json_response(res, http_status::OK, handler());
    }
    catch (const std::exception& e)
    {
        log_error(route + " failed: " + e.what());
        set_json_error(res, http_status::INTERNAL_SERVER_ERROR, "internal_error",
                       "An unexpected error occurred");
    }
}

#endif
