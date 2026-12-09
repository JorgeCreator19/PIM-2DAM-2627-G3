#include "http/listener.hpp"

#include <spdlog/spdlog.h>

#include <utility>

#include "http/session.hpp"

namespace vapor::http {

Listener::Listener(asio::io_context& ioc, const tcp::endpoint& endpoint, const Router& router)
    : ioc_(ioc), acceptor_(asio::make_strand(ioc)), router_(router) {
    acceptor_.open(endpoint.protocol());
    acceptor_.set_option(asio::socket_base::reuse_address(true));
    acceptor_.bind(endpoint);
    acceptor_.listen(asio::socket_base::max_listen_connections);
}

void Listener::run() { do_accept(); }

tcp::endpoint Listener::local_endpoint() const { return acceptor_.local_endpoint(); }

void Listener::do_accept() {
    // Cada conexión recibe su propio strand: sus handlers nunca se ejecutan a la vez.
    acceptor_.async_accept(asio::make_strand(ioc_),
                           beast::bind_front_handler(&Listener::on_accept, shared_from_this()));
}

void Listener::on_accept(beast::error_code ec, tcp::socket socket) {
    if (ec == asio::error::operation_aborted) {
        return;  // el servidor se está cerrando
    }
    if (ec) {
        spdlog::warn("No se pudo aceptar una conexión: {}", ec.message());
    } else {
        std::make_shared<HttpSession>(std::move(socket), router_)->run();
    }
    do_accept();  // seguir aceptando
}

}  // namespace vapor::http
