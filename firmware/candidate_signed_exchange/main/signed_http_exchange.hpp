#pragma once
#include "thm/signed_http_socket_owner.hpp"
namespace thm::qualification {
// One serialized owner per credential store. A caller owns a fresh connected
// stream and closes it on every terminal result. No listener or TLS; EOF
// request framing retained. Successful authenticated reply is attempted once;
// a short write is terminal, never retried. No physical output authority.
enum class ExchangeProgress : std::uint8_t { pending, replied, closed_without_reply, write_failed };
class SignedHttpExchange final {
    candidate::NetworkStatusPort network_;
    candidate::CredentialPort credentials_;
    std::optional<candidate::ApiCredential> bound_{};
    candidate::SignedHttpSocketOwner owner_;
    std::optional<candidate::SessionToken> active_{};
    int fd_{-1};
    bool busy_{};
    [[nodiscard]] candidate::CredentialPort scoped_credentials() const noexcept;
    void clear() noexcept {bound_.reset();active_.reset();fd_=-1;}
public:
    SignedHttpExchange(candidate::NetworkStatusPort,candidate::CredentialPort,candidate::ApiStatusPort,
        thm::MockModes&,candidate::NetworkTick ttl) noexcept;
    SignedHttpExchange(SignedHttpExchange const&)=delete;
    SignedHttpExchange& operator=(SignedHttpExchange const&)=delete;
    [[nodiscard]] bool begin(int,candidate::SessionToken,candidate::NetworkTick expiry,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ExchangeProgress step(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool cancel() noexcept;
};
}
