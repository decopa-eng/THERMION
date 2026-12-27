#pragma once
#include "thm/network_session.hpp"
namespace thm::candidate {
// Deliberately narrow HTTP/1.1 response profile: one 200 response, fixed
// Content-Length, application/json, optional Connection: close. No chunking,
// compression, redirects, pipelining or authentication. Body is opaque here.
struct HttpResponse {
    SessionToken token{};
    std::size_t size{};
    std::array<std::uint8_t,session_capacity> body{};
};
[[nodiscard]] std::optional<HttpResponse> parse_http_response(SessionPayload const&) noexcept;
class HttpResponseReader final {
    NetworkSessionReader session_;
public:
    HttpResponseReader(SessionConsumer consumer,SessionReadPort port) noexcept:
        session_(consumer,TransportLane::http,port){}
    [[nodiscard]] std::optional<HttpResponse> read(SessionToken,std::optional<NetworkTick>) const noexcept;
};
}
