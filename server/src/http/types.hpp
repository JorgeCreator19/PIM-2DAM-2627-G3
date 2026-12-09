#pragma once
// Tipos comunes del módulo HTTP, para no repetir los nombres largos de Boost.Beast.

#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

namespace vapor::http {

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace bhttp = boost::beast::http;
using tcp = boost::asio::ip::tcp;

// Petición y respuesta con el cuerpo como texto (JSON en nuestro caso).
using Request = bhttp::request<bhttp::string_body>;
using Response = bhttp::response<bhttp::string_body>;

}  // namespace vapor::http
