// Punto de entrada del servidor de Vapor.
// S1: solo carga la configuración y la muestra. En S1-S2 se añade aquí:
//   io_context + hilos, signal_set (Ctrl+C), listener HTTP/WebSocket (Beast) y pool de MySQL.

// 1. Lee la configuración (variables de entorno).
// 2. Crea el io_context de Asio: la "cola" donde se ejecutan todas las operaciones asíncronas.
// 3. Registra las rutas en el Router y abre el puerto con el Listener.
// 4. Arranca N hilos que procesan esa cola hasta que llega Ctrl+C (SIGINT) o SIGTERM.

#include <spdlog/spdlog.h>

#include <algorithm>
#include <boost/asio.hpp>
#include <chrono>
#include <csignal>
#include <exception>
#include <memory>
#include <thread>
#include <vector>

#include "config/config.hpp"
#include "http/listener.hpp"
#include "http/router.hpp"
#include "http/routes.hpp"

int main() {
    try {
        const vapor::Config config = vapor::load_config_from_env();
        spdlog::set_level(spdlog::level::from_str(config.log_level));

        const unsigned threads = std::max(1U, std::thread::hardware_concurrency());
        boost::asio::io_context ioc{static_cast<int>(threads)};

        vapor::http::Router router;
        vapor::http::register_health_routes(router, std::chrono::steady_clock::now());

        const auto address = boost::asio::ip::make_address(config.host);
        auto listener = std::make_shared<vapor::http::Listener>(
            ioc, vapor::http::tcp::endpoint{address, config.port}, router);
        listener->run();

        boost::asio::signal_set signals(ioc, SIGINT, SIGTERM);
        signals.async_wait([&ioc](const boost::system::error_code& /*ec*/, int signal) {
            spdlog::info("Señal {} recibida, cerrando el servidor...", signal);
            ioc.stop();
        });

        spdlog::info("Vapor server {} escuchando en http://{}:{} con {} hilos", VAPOR_VERSION,
                     config.host, config.port, threads);
        // Nunca se registran config.jwt_secret ni config.mysql_password.

        // El hilo principal también trabaja: threads - 1 hilos extra + este.
        std::vector<std::thread> pool;
        pool.reserve(threads - 1);
        for (unsigned i = 1; i < threads; ++i) {
            pool.emplace_back([&ioc] { ioc.run(); });
        }
        ioc.run();
        for (auto& t : pool) {
            t.join();
        }

        spdlog::info("Servidor detenido");
        return 0;
    } catch (const std::exception& e) {
        spdlog::critical("No se pudo arrancar: {}", e.what());
        return 1;
    }
}
