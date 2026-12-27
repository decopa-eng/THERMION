#pragma once
#include "thm/network_session.hpp"
#include <string_view>
namespace thm::candidate {
// Copied, bounded message body. No JSON semantics or authenticated provenance.
struct ProtocolMessage {
    SessionToken token{};
    std::size_t size{};
    std::array<std::uint8_t,session_capacity> body{};
};
// Restricted MQTT 3.1.1 inbound QoS 0 PUBLISH; no retained messages.
[[nodiscard]] std::optional<ProtocolMessage> parse_mqtt_publish(SessionPayload const&,std::string_view expected_topic) noexcept;
// Restricted WebSocket server-to-client, one unmasked final UTF-8 text frame.
[[nodiscard]] std::optional<ProtocolMessage> parse_websocket_text(SessionPayload const&) noexcept;
class MqttMessageReader final {
    NetworkSessionReader session_;
public:
    MqttMessageReader(SessionConsumer c,SessionReadPort p) noexcept:session_(c,TransportLane::mqtt,p){}
    [[nodiscard]] std::optional<ProtocolMessage> read(SessionToken,std::string_view,std::optional<NetworkTick>) const noexcept;
};
class WebSocketMessageReader final {
    NetworkSessionReader session_;
public:
    WebSocketMessageReader(SessionConsumer c,SessionReadPort p) noexcept:session_(c,TransportLane::websocket,p){}
    [[nodiscard]] std::optional<ProtocolMessage> read(SessionToken,std::optional<NetworkTick>) const noexcept;
};
namespace protocol_detail {
[[nodiscard]] constexpr bool valid(SessionPayload const& p,TransportLane lane) noexcept {
    return p.token.lane==lane&&p.token.network.link&&p.token.network.address&&p.token.session&&p.token.operation&&p.size&&p.size<=p.bytes.size();
}
[[nodiscard]] constexpr ProtocolMessage copy(SessionPayload const& p,std::size_t offset) noexcept {
    ProtocolMessage result{p.token,p.size-offset,{}};
    for(std::size_t i=0;i<result.size;++i)result.body[i]=p.bytes[offset+i];
    return result;
}
}
}
