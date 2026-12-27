#pragma once
#include "challenge_client.hpp"
#include "signed_reply_server.hpp"
#include "owned_loopback_exchange.hpp"
namespace thm::qualification {
// One local connection attempt, no DNS, external address, retry or identity
// inference. Caller supplies a trusted local listener port and monotonic
// local deadline. Only a confirmed connected descriptor can transfer out.
enum class LoopbackConnectProgress : std::uint8_t { pending, connected, refused };
class LoopbackConnector final {
    OwnedStream stream_{};
    std::optional<candidate::NetworkTick> last_{};
    candidate::NetworkTick deadline_{};
    std::uint16_t port_{};
    bool started_{},connected_{},terminal_{};
public:
    LoopbackConnector() noexcept=default;
    LoopbackConnector(LoopbackConnector const&)=delete;
    LoopbackConnector& operator=(LoopbackConnector const&)=delete;
    [[nodiscard]] bool begin(std::uint16_t port,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick> now) noexcept;
    [[nodiscard]] LoopbackConnectProgress step(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<OwnedStream> take(std::optional<candidate::NetworkTick>) noexcept;
    void cancel() noexcept;
};
enum class ConnectedClientStart : std::uint8_t { pending, started, refused };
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
    ChallengeClient* client_{};
    SignedReplyServer* server_{};
    OwnedStream stream_{};
    std::array<std::uint8_t,260> input_{};
    std::size_t used_{};
    candidate::SessionToken token_{};
    candidate::NetworkTick deadline_{};
    std::optional<candidate::NetworkTick> last_{};
    bool busy_{},retired_{};
    void close_stream(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool clock(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool take(OwnedStream&&) noexcept;
public:
    explicit ChallengeTcp(ChallengeClient& client) noexcept:client_(&client){}
    explicit ChallengeTcp(SignedReplyServer& server) noexcept:server_(&server){}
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
    enum class Phase : std::uint8_t { idle, connecting, exchanging, terminal };
    LoopbackConnector connector_;
    ChallengeTcp tcp_;
    candidate::ApiRequest request_{};
    candidate::NetworkTick deadline_{};
    Phase phase_{Phase::idle};
    bool busy_{};
public:
    explicit LocalClientExchange(ChallengeClient& client) noexcept:tcp_(client){}
    LocalClientExchange(LocalClientExchange const&)=delete;
    LocalClientExchange& operator=(LocalClientExchange const&)=delete;
    // Raw qualification entry. Prefer the immutable issuer-bound path.
    [[nodiscard]] bool begin(std::uint16_t port,candidate::ApiRequest,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool begin_issued(std::uint16_t port,IssuedLocalRequest const&,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick>) noexcept;
    void cancel(std::optional<candidate::NetworkTick>) noexcept;
};
}
