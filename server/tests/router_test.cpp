// Tests del Router y de GET /health, sin red: se construye la petición a mano.

#include "http/router.hpp"

#include <gtest/gtest.h>

#include <boost/json.hpp>
#include <chrono>
#include <stdexcept>
#include <string>

#include "http/responses.hpp"
#include "http/routes.hpp"

using vapor::http::bhttp::field;
using vapor::http::bhttp::status;
using vapor::http::bhttp::verb;

namespace {

vapor::http::Request make_request(verb method, const std::string& target) {
    vapor::http::Request req{method, target, 11};
    req.keep_alive(true);
    return req;
}

class RouterTest : public ::testing::Test {
  protected:
    void SetUp() override {
        vapor::http::register_health_routes(router, std::chrono::steady_clock::now());
    }
    vapor::http::Router router;
};

}  // namespace

TEST_F(RouterTest, HealthDevuelve200ConJson) {
    const auto res = router.handle(make_request(verb::get, "/health"));
    EXPECT_EQ(res.result(), status::ok);
    EXPECT_EQ(res[field::content_type], "application/json; charset=utf-8");

    const auto body = boost::json::parse(res.body()).as_object();
    EXPECT_EQ(body.at("status").as_string(), "ok");
    EXPECT_EQ(body.at("version").as_string(), VAPOR_VERSION);
    EXPECT_GE(body.at("uptime_s").as_int64(), 0);
}

TEST_F(RouterTest, IgnoraLaQueryString) {
    EXPECT_EQ(router.handle(make_request(verb::get, "/health?x=1")).result(), status::ok);
}

TEST_F(RouterTest, RutaDesconocidaDevuelve404) {
    const auto res = router.handle(make_request(verb::get, "/no-existe"));
    EXPECT_EQ(res.result(), status::not_found);
    const auto body = boost::json::parse(res.body()).as_object();
    EXPECT_EQ(body.at("error").as_string(), "not_found");
    EXPECT_TRUE(body.contains("message"));
}

TEST_F(RouterTest, MetodoNoPermitidoDevuelve405ConAllow) {
    const auto res = router.handle(make_request(verb::post, "/health"));
    EXPECT_EQ(res.result(), status::method_not_allowed);
    EXPECT_EQ(res[field::allow], "GET");
}

TEST_F(RouterTest, ExcepcionEnHandlerDevuelve500SinDetalles) {
    router.add(verb::get, "/rompe", [](const vapor::http::Request&) -> vapor::http::Response {
        throw std::runtime_error("detalle interno secreto");
    });
    const auto res = router.handle(make_request(verb::get, "/rompe"));
    EXPECT_EQ(res.result(), status::internal_server_error);
    EXPECT_EQ(res.body().find("secreto"), std::string::npos);
}

TEST_F(RouterTest, RespetaKeepAlive) {
    auto req = make_request(verb::get, "/health");
    req.keep_alive(false);
    EXPECT_FALSE(router.handle(req).keep_alive());
}
