#include "http/responses.hpp"
#include <nlohmann/json.hpp>

void set_json_response(httplib::Response& res, int status, const std::string& body)
{
    res.status = status;
    res.set_content(body, "application/json");
}

void set_json_error(httplib::Response& res,
                    int status,
                    const char* type,
                    const char* message)
{
    nlohmann::json body;
    body["status"] = "error";
    body["type"] = type;
    body["message"] = message;
    set_json_response(res, status, body.dump());
}
