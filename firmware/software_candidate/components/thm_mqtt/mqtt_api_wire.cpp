#include "thm/api_wire.hpp"
#include "thm/protocol_messages.hpp"
namespace thm::candidate {
std::optional<SessionPayload> decode_mqtt_api(SessionPayload const& p) noexcept {
    auto m=parse_mqtt_publish(p,"thermion/api/v2");
    if(!m||m->size!=api_wire_body_size)return {};
    return SessionPayload{m->token,m->size,m->body};
}
}
