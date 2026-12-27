#pragma once
#include "thm/native_api_contract.hpp"
#include <span>
namespace thm::candidate {
// Shared structural fields following the envelope version byte. Callers
// must independently enforce their exact envelope size and version.
[[nodiscard]] std::optional<ApiRequest> decode_api_request_fields(SessionToken,std::span<std::uint8_t const>) noexcept;
[[nodiscard]] std::optional<ApiRequest> decode_api_request(SessionPayload const&) noexcept;
// Consumes a single assembled application envelope; no printer observation
// conversion, no socket/HTTP request parser, and no transport authority.
class NativeApiIngress final {
    friend class SignedApiIngress;
    NetworkSessionReader session_;
    NetworkStatusPort network_;
    ApiGrantPort grants_;
    ApiStatusPort status_;
    RemoteStopPort stop_;
    NetworkTick const ttl_;
    // Private typed dispatch. Only the enclosing signed composition may
    // bypass re-decoding after its own exact session/envelope validation.
    // This still performs all live authorization and STOP-owner checks.
    [[nodiscard]] ApiReply dispatch(ApiRequest,std::optional<NetworkTick>) const noexcept;
public:
    NativeApiIngress(TransportLane lane,SessionReadPort s,NetworkStatusPort n,ApiGrantPort g,ApiStatusPort status,RemoteStopPort stop,NetworkTick ttl) noexcept:
        session_(SessionConsumer::api,lane,s),network_(n),grants_(g),status_(status),stop_(stop),ttl_(ttl){}
    [[nodiscard]] ApiReply handle(SessionToken,std::optional<NetworkTick>) const noexcept;
};
}
