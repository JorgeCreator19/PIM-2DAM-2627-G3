#include "http/responses.hpp"

namespace vapor::http {

Response json_response(const Request& req, bhttp::status status, const boost::json::value& body) {
    Response res{status, req.version()};
    res.set(bhttp::field::server, "vapor");
    res.set(bhttp::field::content_type, "application/json; charset=utf-8");
    res.keep_alive(req.keep_alive());
    res.body() = boost::json::serialize(body);
    res.prepare_payload();  // calcula Content-Length
    return res;
}

Response error_response(const Request& req, bhttp::status status, std::string_view code,
                        std::string_view message) {
    return json_response(req, status, boost::json::object{{"error", code}, {"message", message}});
}

}  // namespace vapor::http
