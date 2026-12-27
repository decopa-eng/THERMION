#pragma once
#include "thm/api_credentials.hpp"
namespace thm::candidate {
// Closed native endpoint profile. No socket, handshake, TLS or response writer.
inline constexpr std::size_t api_wire_body_size=122;
[[nodiscard]] std::optional<SessionPayload> decode_http_api(SessionPayload const&) noexcept;
[[nodiscard]] std::optional<SessionPayload> decode_mqtt_api(SessionPayload const&) noexcept;
[[nodiscard]] std::optional<SessionPayload> decode_websocket_api(SessionPayload const&) noexcept;
// Client-side serialization only: a trusted signer must supply the proof.
[[nodiscard]] std::optional<SessionPayload> encode_web_ui_proof(SignedApiProof const&) noexcept;
class ApiWireInput final {
    NetworkSessionReader input_;
    TransportLane const lane_;
public:
    ApiWireInput(TransportLane lane,SessionReadPort p) noexcept:input_(SessionConsumer::api,lane,p),lane_(lane){}
    ApiWireInput(ApiWireInput const&)=delete;
    ApiWireInput& operator=(ApiWireInput const&)=delete;
    [[nodiscard]] std::optional<SessionPayload> read(SessionToken,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] SessionReadPort port() & noexcept;
    SessionReadPort port() &&=delete;
};
}
