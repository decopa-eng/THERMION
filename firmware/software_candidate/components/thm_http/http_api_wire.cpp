#include "thm/api_wire.hpp"
#include "thm/protocol_messages.hpp"
namespace thm::candidate {
std::optional<SessionPayload> decode_http_api(SessionPayload const& p) noexcept {
    // Canonical profile only: exact path, authority and headers; no duplicate
    // headers, transfer encoding, extra messages, or general HTTP parser.
    constexpr std::string_view header="POST /v2/api HTTP/1.1\r\nHost: thermion.local\r\nContent-Type: application/octet-stream\r\nContent-Length: 122\r\n\r\n";
    static_assert(header.size()+api_wire_body_size<=session_capacity);
    if(!protocol_detail::valid(p,TransportLane::http)||p.size!=header.size()+api_wire_body_size)return {};
    for(std::size_t i=0;i<header.size();++i)if(p.bytes[i]!=static_cast<std::uint8_t>(header[i]))return {};
    auto body=protocol_detail::copy(p,header.size());return SessionPayload{body.token,body.size,body.body};
}
}
