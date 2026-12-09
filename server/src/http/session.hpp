#pragma once
// Una HttpSession por cada cliente conectado: lee una petición, pide la
// respuesta al Router, la escribe y, si el cliente usa keep-alive, vuelve a
// leer.
//
// Todo es asíncrono: cada paso termina pidiendo a Asio "avísame cuando acabe" y
// devuelve el control. Por eso la sesión vive en un shared_ptr: cada operación
// pendiente guarda una copia (shared_from_this) y la sesión se destruye sola
// cuando ya no queda ninguna.

#include <cstddef>
#include <memory>
#include <optional>

#include "http/router.hpp"
#include "http/types.hpp"

namespace vapor::http {

class HttpSession : public std::enable_shared_from_this<HttpSession> {
public:
  HttpSession(tcp::socket &&socket, const Router &router);

  void run();

private:
  void do_read();
  void on_read(beast::error_code ec, std::size_t bytes);
  void send(Response &&response);
  void on_write(bool keep_alive, beast::error_code ec, std::size_t bytes);
  void do_close();

  beast::tcp_stream stream_;
  beast::flat_buffer buffer_;
  std::optional<bhttp::request_parser<bhttp::string_body>> parser_;
  Response response_; // debe vivir hasta que termine async_write
  const Router &router_;
};

} // namespace vapor::http
