#include "http/router.hpp"

#include <spdlog/spdlog.h>

#include <exception>
#include <string>
#include <utility>

#include "http/responses.hpp"

namespace vapor::http {

std::string_view path_of(std::string_view target) {
    const auto query = target.find('?');
    return query == std::string_view::npos ? target : target.substr(0, query);
}

void Router::add(bhttp::verb method, std::string path, Handler handler) {
    routes_[std::move(path)][method] = std::move(handler);
}

Response Router::handle(const Request& req) const {
    const auto path = path_of(req.target());

    const auto route = routes_.find(path);
    if (route == routes_.end()) {
        return error_response(req, bhttp::status::not_found, "not_found", "Ruta no encontrada");
    }

    const auto& methods = route->second;
    const auto handler = methods.find(req.method());
    if (handler == methods.end()) {
        Response res = error_response(req, bhttp::status::method_not_allowed, "method_not_allowed",
                                      "Método no permitido en esta ruta");
        std::string allow;
        for (const auto& [method, unused] : methods) {
            if (!allow.empty()) {
                allow += ", ";
            }
            allow += std::string(bhttp::to_string(method));
        }
        res.set(bhttp::field::allow, allow);
        return res;
    }

    try {
        return handler->second(req);
    } catch (const std::exception& e) {
        // Nunca se devuelve el detalle al cliente: puede contener información interna.
        spdlog::error("Excepción en {} {}: {}", std::string(req.method_string()), std::string(path),
                      e.what());
        return error_response(req, bhttp::status::internal_server_error, "internal_error",
                              "Error interno del servidor");
    }
}

}  // namespace vapor::http
