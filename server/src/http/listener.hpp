#pragma once
// Listener: escucha en un puerto y crea una HttpSession por cada conexión nueva.

#include <memory>

#include "http/router.hpp"
#include "http/types.hpp"

namespace vapor::http {

class Listener : public std::enable_shared_from_this<Listener> {
  public:
    // Abre el puerto. Lanza boost::system::system_error si no puede (p. ej. puerto ocupado).
    Listener(asio::io_context& ioc, const tcp::endpoint& endpoint, const Router& router);

    void run();

    // Puerto real en el que escucha (útil en los tests, que piden el puerto 0 = cualquiera libre).
    [[nodiscard]] tcp::endpoint local_endpoint() const;

  private:
    void do_accept();
    void on_accept(beast::error_code ec, tcp::socket socket);

    asio::io_context& ioc_;
    tcp::acceptor acceptor_;
    const Router& router_;
};

}  // namespace vapor::http
