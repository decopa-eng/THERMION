#pragma once
#include "thm/api_wire.hpp"
#include "thm/network_session_owner.hpp"
namespace thm::candidate {
// Restricted, one-shot pre-authentication HTTP stream receiver. A caller-owned
// fresh connected descriptor must be kept open and unchanged until completion;
// the caller must close it on all outcomes. No listen/connect, write, TLS or
// authentication. EOF is the explicit fixture/half-close framing boundary.
// The serialized caller supplies monotonic logical ticks and invokes step
// only as needed; one nonblocking recv per step, no busy wait.
enum class ApiSocketProgress : std::uint8_t { pending, unverified_frame, retired };
class ApiEofSocketIngress final {
    NetworkStatusPort network_;
    HttpSessionOwner session_;
    ApiWireInput wire_;
    int const fd_;
    SessionToken const token_;
    NetworkTick const expiry_;
    std::optional<NetworkTick> last_now_{};
    std::array<std::uint8_t,session_capacity+1> buffer_{};
    std::size_t received_{};
    bool started_{},done_{},ready_{};
    [[nodiscard]] ApiSocketProgress retire() noexcept;
public:
    ApiEofSocketIngress(NetworkStatusPort,int,SessionToken,NetworkTick expiry) noexcept;
    ApiEofSocketIngress(ApiEofSocketIngress const&)=delete;
    ApiEofSocketIngress& operator=(ApiEofSocketIngress const&)=delete;
    [[nodiscard]] ApiSocketProgress step(std::optional<NetworkTick>) noexcept;
    // Consumes exactly once. Never a grant: the existing signed API verifier
    // must validate the returned envelope before any application operation.
    [[nodiscard]] std::optional<SessionPayload> take_unverified(std::optional<NetworkTick>) noexcept;
};
}
