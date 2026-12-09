#pragma once
// Router: decide qué función atiende cada petición según su método y su ruta.
// Se rellena al arrancar (antes de aceptar conexiones) y después solo se lee,
// así que varios hilos pueden usarlo a la vez sin mutex.

#include <functional>
#include <map>
#include <string>
#include <string_view>

#include "http/types.hpp"

namespace vapor::http {

class Router {
  public:
    using Handler = std::function<Response(const Request&)>;

    // Registra un handler. Ejemplo: router.add(bhttp::verb::get, "/health", handler);
    void add(bhttp::verb method, std::string path, Handler handler);

    // Devuelve siempre una respuesta: la del handler, o un error JSON
    // 404 (ruta desconocida), 405 (método no permitido) o 500 (excepción en el handler).
    [[nodiscard]] Response handle(const Request& req) const;

  private:
    // ruta -> (método -> handler)
    std::map<std::string, std::map<bhttp::verb, Handler>, std::less<>> routes_;
};

// "/users/search?q=jor" -> "/users/search". La query string no forma parte de la ruta.
std::string_view path_of(std::string_view target);

}  // namespace vapor::http
