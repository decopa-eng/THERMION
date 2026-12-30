#pragma once
#include "challenge_client.hpp"
#include "signed_reply_server.hpp"
#include "owned_loopback_exchange.hpp"
namespace thm::qualification {
enum class ConnectedClientStart : std::uint8_t { pending, started, refused };
// Raw fixtures may supply independent synthetic epochs. Only the concrete
// platform runtime uses the boot-local monotonic microsecond clock.
enum class ChallengeClock : std::uint8_t { supplied, platform };
enum class ChallengeTcpProgress : std::uint8_t { pending, sent, verified, refused, io_failed };
struct ChallengeTcpResult {
    ChallengeTcpProgress progress{ChallengeTcpProgress::refused};
    std::optional<VerifiedReplyClaim> claim{};
};
// Local TCP qualification, one socket at a time. The selected protocol
// owner must outlive this adapter and may not be driven elsewhere while
// active. Each accepted descriptor transfers exclusive ownership.
// Caller supplies the independently reserved server token and monotonic
// local ticks. No discovery, TLS, legacy protocol fallback or physical I/O.
class ChallengeTcp final {
    friend class LocalClientExchange;
    friend class ChallengeListener; // Share its immutable clock mode, not a second clock policy.
    ChallengeClient* client_{};
    SignedReplyServer* server_{};
    OwnedStream stream_{};
    std::array<std::uint8_t,260> input_{};
    std::size_t used_{};
    candidate::SessionToken token_{};
    candidate::NetworkTick deadline_{};
    std::optional<candidate::NetworkTick> last_{};
    bool busy_{},retired_{};
    const ChallengeClock clock_mode_{ChallengeClock::supplied};
    void close_stream(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool finish_close(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool clock(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool take(OwnedStream&&) noexcept;
    // Abort before signing, ingress or further I/O and before publishing
    // late local completion if a callback/socket boundary consumes the
    // original platform-domain budget. Already emitted bytes are not undone.
    [[nodiscard]] bool refresh_tick(std::optional<candidate::NetworkTick>&) noexcept;
public:
    explicit ChallengeTcp(ChallengeClient& client,ChallengeClock clock=ChallengeClock::supplied) noexcept:
        client_(&client),clock_mode_(clock){}
    explicit ChallengeTcp(SignedReplyServer& server,ChallengeClock clock=ChallengeClock::supplied) noexcept:
        server_(&server),clock_mode_(clock){}
    ~ChallengeTcp();
    ChallengeTcp(ChallengeTcp const&)=delete;
    ChallengeTcp& operator=(ChallengeTcp const&)=delete;
    [[nodiscard]] bool begin_client(OwnedStream&&,candidate::ApiRequest,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    // No request is reserved until a local connection is confirmed. Caller
    // supplies request and deadline on each poll; no request is retained
    // while pending. Busy/wrong-role refusal leaves connector untouched.
    [[nodiscard]] ConnectedClientStart start_connected_client(LoopbackConnector&,candidate::ApiRequest,
        candidate::NetworkTick deadline,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool begin_server(OwnedStream&&,candidate::SessionToken,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick>) noexcept;
    void cancel(std::optional<candidate::NetworkTick>) noexcept;
};
// One immutable local operation from connect to verified reply. Client
// outlives the owner and is exclusively driven by it while active. No
// request reservation before connection confirmation; no automatic retry.
class LocalClientExchange final {
    friend class LocalIssuedExchange;
    enum class Phase : std::uint8_t { idle, connecting, exchanging, terminal };
    LoopbackConnector connector_;
    ChallengeTcp tcp_;
    candidate::ApiRequest request_{};
    candidate::NetworkTick deadline_{};
    Phase phase_{Phase::idle};
    bool busy_{};
    [[nodiscard]] bool completion_current(std::optional<candidate::NetworkTick>) const noexcept;
public:
    explicit LocalClientExchange(ChallengeClient& client,ChallengeClock clock=ChallengeClock::supplied) noexcept:
        tcp_(client,clock){}
    LocalClientExchange(LocalClientExchange const&)=delete;
    LocalClientExchange& operator=(LocalClientExchange const&)=delete;
    // Raw qualification entry. Prefer the immutable issuer-bound path.
    // Platform mode rechecks the original deadline before and after
    // connection start, including the live credential preflight.
    [[nodiscard]] bool begin(std::uint16_t port,candidate::ApiRequest,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool begin_issued(std::uint16_t port,IssuedLocalRequest const&,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick>) noexcept;
    void cancel(std::optional<candidate::NetworkTick>) noexcept;
};
}
