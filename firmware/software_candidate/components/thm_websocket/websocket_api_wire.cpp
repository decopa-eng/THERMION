#include "thm/api_wire.hpp"
#include "thm/protocol_messages.hpp"
namespace thm::candidate {
std::optional<SessionPayload> decode_websocket_api(SessionPayload const& p) noexcept {
    // Client-to-server single final masked binary frame. No extension,
    // continuation or control frames. Masking is not authentication.
    static_assert(api_wire_body_size<126&&api_wire_body_size+6<=session_capacity);
    if(!protocol_detail::valid(p,TransportLane::websocket)||p.size!=api_wire_body_size+6||
       p.bytes[0]!=0x82||p.bytes[1]!=(0x80U|api_wire_body_size))return {};
    SessionPayload result{p.token,api_wire_body_size,{}};
    for(std::size_t i=0;i<result.size;++i)result.bytes[i]=p.bytes[6+i]^p.bytes[2+i%4];
    return result;
}
}
