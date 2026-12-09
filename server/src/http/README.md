# Servidor HTTP

- `types.hpp`: alias de Boost.Beast (Request, Response, tcp...).
- `listener`: abre el puerto y acepta conexiones; crea una `HttpSession` por cliente.
- `session`: lee una petición, pide la respuesta al `Router` y la escribe (keep-alive, timeout de 30 s, límite de 1 MB).
- `router`: (método, ruta) -> handler; devuelve 404/405/500 en JSON.
- `responses`: `json_response` y `error_response` con el formato de docs/protocolo.md.
- `routes`: registro de rutas por historia (`register_health_routes`, después `register_auth_routes`...).
