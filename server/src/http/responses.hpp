#pragma once
// Respuestas JSON con el formato común de Vapor (ver docs/protocolo.md).

#include <boost/json.hpp>
#include <string_view>

#include "http/types.hpp"

namespace vapor::http {

// Respuesta con un cuerpo JSON. Copia la versión HTTP y el keep-alive de la petición.
Response json_response(const Request& req, bhttp::status status, const boost::json::value& body);

// Error con la forma {"error":"codigo","message":"texto legible"}.
Response error_response(const Request& req, bhttp::status status, std::string_view code,
                        std::string_view message);

}  // namespace vapor::http
