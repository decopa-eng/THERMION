#pragma once
#include "thm/api_eof_socket_ingress.hpp"
#include "thm/signed_api_ingress.hpp"
namespace thm::candidate {
enum class SignedSocketProgress : std::uint8_t { pending, finished, refused };
struct SignedSocketResult {
    SignedSocketProgress progress{SignedSocketProgress::refused};
    ApiReply reply{};
};
// Serialized native-only composition, ONE lifetime per credential store.
// Caller owns each fresh stream descriptor and closes it on all outcomes.
// No socket listener, response writer, TLS, hardware or output authority.
class SignedHttpSocketOwner final {
    NetworkStatusPort network_;
    std::optional<ApiEofSocketIngress> receiver_{};
    std::optional<SessionToken> active_{},watermark_{};
    std::optional<NetworkTick> last_now_{};
    bool busy_{},terminal_{};
    SignedApiIngress signed_;
    [[nodiscard]] bool clock(std::optional<NetworkTick>) noexcept;
    [[nodiscard]] SessionReadPort input() noexcept;
public:
    SignedHttpSocketOwner(NetworkStatusPort,CredentialPort,ApiStatusPort,thm::MockModes&,NetworkTick ttl) noexcept;
    SignedHttpSocketOwner(SignedHttpSocketOwner const&)=delete;
    SignedHttpSocketOwner& operator=(SignedHttpSocketOwner const&)=delete;
    [[nodiscard]] bool begin(int,SessionToken,NetworkTick expiry,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] SignedSocketResult step(std::optional<NetworkTick>) noexcept;
    [[nodiscard]] bool cancel() noexcept;
};
}
