#include "http/session.hpp"

#include <spdlog/spdlog.h>

#include <chrono>
#include <string>
#include <utility>

#include "http/responses.hpp"

namespace vapor::http {

namespace {
// La API solo recibe JSON pequeño: los archivos van directos a SeaweedFS (HO22).
constexpr std::size_t kMaxBodyBytes = 1024 * 1024;
// Si un cliente no termina de enviar la petición en este tiempo, se corta.
constexpr auto kTimeout = std::chrono::seconds(30);
}  // namespace

HttpSession::HttpSession(tcp::socket&& socket, const Router& router)
    : stream_(std::move(socket)), router_(router) {}

void HttpSession::run() {
    // El socket se creó con un strand (ver Listener): dispatch garantiza que todo
    // lo de esta sesión se ejecute en orden, aunque haya varios hilos.
    asio::dispatch(stream_.get_executor(),
                   beast::bind_front_handler(&HttpSession::do_read, shared_from_this()));
}

void HttpSession::do_read() {
    parser_.emplace();  // un parser nuevo por petición
    parser_->body_limit(kMaxBodyBytes);
    stream_.expires_after(kTimeout);
    bhttp::async_read(stream_, buffer_, *parser_,
                      beast::bind_front_handler(&HttpSession::on_read, shared_from_this()));
}

void HttpSession::on_read(beast::error_code ec, std::size_t /*bytes*/) {
    if (ec == bhttp::error::end_of_stream) {
        do_close();  // el cliente cerró la conexión: normal
        return;
    }
    if (ec == bhttp::error::body_limit) {
        spdlog::warn("Petición rechazada: cuerpo de más de 1 MB");
        Request too_big;
        too_big.version(11);
        too_big.keep_alive(false);
        send(error_response(too_big, bhttp::status::payload_too_large, "payload_too_large",
                            "El cuerpo de la petición supera 1 MB"));
        return;
    }
    if (ec) {
        // Timeout, conexión cortada, petición mal formada...: se registra y se cierra.
        spdlog::debug("Lectura HTTP terminada: {}", ec.message());
        return;
    }

    Request req = parser_->release();
    const auto start = std::chrono::steady_clock::now();
    Response res = router_.handle(req);
    const auto ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

    // Solo método, ruta, estado y tiempo. Nunca cuerpos ni cabeceras (contraseñas, tokens).
    spdlog::info("{} {} -> {} ({:.1f} ms)", std::string(req.method_string()),
                 std::string(path_of(req.target())), res.result_int(), ms);
    send(std::move(res));
}

void HttpSession::send(Response&& response) {
    response_ = std::move(response);
    const bool keep_alive = response_.keep_alive();
    bhttp::async_write(
        stream_, response_,
        beast::bind_front_handler(&HttpSession::on_write, shared_from_this(), keep_alive));
}

void HttpSession::on_write(bool keep_alive, beast::error_code ec, std::size_t /*bytes*/) {
    if (ec) {
        spdlog::debug("Escritura HTTP fallida: {}", ec.message());
        return;
    }
    if (!keep_alive) {
        do_close();
        return;
    }
    do_read();  // misma conexión, siguiente petición
}

void HttpSession::do_close() {
    beast::error_code ec;
    stream_.socket().shutdown(tcp::socket::shutdown_send, ec);  // error ignorado a propósito
}

}  // namespace vapor::http
