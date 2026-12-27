#pragma once
#include "owned_loopback_exchange.hpp"
namespace thm::qualification {
// Isolated local listener, one serialized owner for the whole credential
// store lifetime. Never derives network identity from socket/SDK events.
// No external bind, TLS, production readiness or physical authority.
enum class LocalAccept : std::uint8_t { pending, accepted, rejected, retired };
class LoopbackListener final {
    candidate::NetworkStatusPort network_;
    candidate::CredentialPort credentials_;
    std::optional<candidate::ApiCredential> bound_{};
    OwnedLoopbackExchange exchange_;
    OwnedStream listener_{};
    std::optional<candidate::NetworkIdentity> identity_{};
    std::optional<candidate::NetworkTick> last_now_{};
    candidate::NetworkTick expiry_{};
    bool opened_{},active_{},retired_{},busy_{};
    std::uint16_t port_{};
    [[nodiscard]] candidate::CredentialPort scoped_credentials() const noexcept;
    [[nodiscard]] bool live(std::optional<candidate::NetworkTick>) noexcept;
    void retire() noexcept;
public:
    LoopbackListener(candidate::NetworkStatusPort,candidate::CredentialPort,
        candidate::ApiStatusPort,thm::MockModes&,candidate::NetworkTick ttl) noexcept;
    ~LoopbackListener();
    LoopbackListener(LoopbackListener const&)=delete;
    LoopbackListener& operator=(LoopbackListener const&)=delete;
    [[nodiscard]] bool open(candidate::NetworkTick expiry,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::uint16_t port() const noexcept{return port_;}
    [[nodiscard]] LocalAccept accept_once(candidate::SessionToken,candidate::NetworkTick expiry,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ExchangeProgress step(std::optional<candidate::NetworkTick>) noexcept;
    void stop() noexcept;
};
}
