#pragma once
#include "signed_http_exchange.hpp"
#include "local_stream.hpp"
namespace thm::qualification {
// Qualification-only local IPv4 TCP exchange. No listener, remote peer,
// TLS, real network authority or physical output. Serialized use only.
// Every accepted transfer is closed on failure, completion, cancel or
// destruction. Rejected concurrent transfers remain with the caller.
class OwnedLoopbackExchange final {
    SignedHttpExchange exchange_;
    OwnedStream stream_{};
    bool busy_{};
public:
    OwnedLoopbackExchange(candidate::NetworkStatusPort,candidate::CredentialPort,
        candidate::ApiStatusPort,thm::MockModes&,candidate::NetworkTick ttl) noexcept;
    ~OwnedLoopbackExchange();
    OwnedLoopbackExchange(OwnedLoopbackExchange const&)=delete;
    OwnedLoopbackExchange& operator=(OwnedLoopbackExchange const&)=delete;
    [[nodiscard]] bool begin(OwnedStream&&,candidate::SessionToken,candidate::NetworkTick,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ExchangeProgress step(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool cancel() noexcept;
};
}
