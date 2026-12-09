#include "http/routes.hpp"

#include <boost/json.hpp>

#include "http/responses.hpp"

namespace vapor::http {

void register_health_routes(Router& router, std::chrono::steady_clock::time_point started) {
    router.add(bhttp::verb::get, "/health", [started](const Request& req) {
        const auto uptime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - started);
        return json_response(
            req, bhttp::status::ok,
            boost::json::object{
                {"status", "ok"}, {"version", VAPOR_VERSION}, {"uptime_s", uptime.count()}});
    });
}

}  // namespace vapor::http
