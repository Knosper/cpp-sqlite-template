#ifndef HTTP_RESPONSES_HPP
#define HTTP_RESPONSES_HPP

#include "platform.hpp"
#include "httplib/httplib.h"
#include <string>

void set_json_response(httplib::Response& res, int status, const std::string& body);

void set_json_error(httplib::Response& res,
                    int status,
                    const char* type,
                    const char* message);

#endif
