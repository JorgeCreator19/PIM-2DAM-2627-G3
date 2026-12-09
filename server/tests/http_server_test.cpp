// Test de integración: arranca el servidor de verdad en un puerto libre y le hace
// una petición HTTP real, como haría la app. Comprueba Listener + HttpSession + Router.

#include <gtest/gtest.h>

#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/json.hpp>
#include <chrono>
#include <memory>
#include <thread>

#include "http/listener.hpp"
#include "http/router.hpp"
#include "http/routes.hpp"

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace bhttp = boost::beast::http;
using tcp = asio::ip::tcp;

namespace {

// Hace una petición y devuelve la respuesta, con un cliente síncrono de Beast.
bhttp::response<bhttp::string_body> request(const tcp::endpoint& server, bhttp::verb method,
                                            const char* target) {
    asio::io_context client_ioc;
    beast::tcp_stream stream(client_ioc);
    stream.connect(server);

    bhttp::request<bhttp::empty_body> req{method, target, 11};
    req.set(bhttp::field::host, "127.0.0.1");
    req.keep_alive(false);
    bhttp::write(stream, req);

    beast::flat_buffer buffer;
    bhttp::response<bhttp::string_body> res;
    bhttp::read(stream, buffer, res);

    beast::error_code ec;
    stream.socket().shutdown(tcp::socket::shutdown_both, ec);
    return res;
}

class HttpServerTest : public ::testing::Test {
  protected:
    void SetUp() override {
        vapor::http::register_health_routes(router, std::chrono::steady_clock::now());
        // Puerto 0: el sistema elige uno libre, así el test no choca con nada.
        listener = std::make_shared<vapor::http::Listener>(
            ioc, tcp::endpoint{asio::ip::make_address("127.0.0.1"), 0}, router);
        listener->run();
        server_thread = std::thread([this] { ioc.run(); });
    }

    void TearDown() override {
        ioc.stop();
        server_thread.join();
    }

    asio::io_context ioc;
    vapor::http::Router router;
    std::shared_ptr<vapor::http::Listener> listener;
    std::thread server_thread;
};

}  // namespace

TEST_F(HttpServerTest, HealthPorRedDevuelve200) {
    const auto res = request(listener->local_endpoint(), bhttp::verb::get, "/health");
    EXPECT_EQ(res.result(), bhttp::status::ok);
    EXPECT_EQ(boost::json::parse(res.body()).as_object().at("status").as_string(), "ok");
}

TEST_F(HttpServerTest, VariasPeticionesSeguidas) {
    for (int i = 0; i < 20; ++i) {
        EXPECT_EQ(request(listener->local_endpoint(), bhttp::verb::get, "/health").result(),
                  bhttp::status::ok);
    }
}

TEST_F(HttpServerTest, RutaDesconocidaPorRedDevuelve404) {
    EXPECT_EQ(request(listener->local_endpoint(), bhttp::verb::get, "/nada").result(),
              bhttp::status::not_found);
}
