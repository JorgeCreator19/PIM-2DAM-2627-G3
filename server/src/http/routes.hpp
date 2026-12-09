#pragma once
// Registro de rutas. Cada historia añadirá aquí su función (register_auth_routes en HO1, ...).

#include <chrono>

#include "http/router.hpp"

namespace vapor::http {

// GET /health -> {"status":"ok","version":"0.1.0","uptime_s":12}
void register_health_routes(Router& router, std::chrono::steady_clock::time_point started);

}  // namespace vapor::http
