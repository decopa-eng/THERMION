#pragma once
#include "challenge_tcp.hpp"
#include "platform_entropy.hpp"
namespace thm::qualification {
// Isolated loopback only. A trusted caller reserves the token independently;
// neither TCP nor raw network events establish identity. Owns its signer for
// one credential lifetime, without exposing a typed or legacy fallback.
enum class ChallengeAccept : std::uint8_t { pending, accepted, rejected, retired };
class ChallengeListener final {
    friend class LocalIssuedRuntime;
    friend class LocalIssuedExchange;
    friend class LocalIssuedService;
    candidate::NetworkStatusPort network_;
    candidate::CredentialPort credentials_;
    PeerProvisionOwner* provision_{};
    std::optional<candidate::ApiCredential> bound_;
    bool opened_{},active_{},retired_{},busy_{};
    SignedReplyServer server_;
    ChallengeTcp transport_;
    OwnedStream listener_{};
    std::optional<candidate::NetworkTick> last_{};
    candidate::NetworkTick expiry_{};
    std::uint64_t watermark_{};
    std::uint16_t port_{};
    std::optional<candidate::SessionToken> reserved_{};
    candidate::NetworkTick reserved_deadline_{};
    [[nodiscard]] candidate::CredentialPort scoped_credentials() const noexcept;
    [[nodiscard]] bool live(std::optional<candidate::NetworkTick>) noexcept;
    void retire() noexcept;
    [[nodiscard]] bool eligible(candidate::SessionToken,candidate::NetworkTick,candidate::NetworkTick) const noexcept;
    [[nodiscard]] bool admission_current(std::optional<candidate::NetworkTick>&,candidate::NetworkTick deadline) noexcept;
    [[nodiscard]] bool reserve_snapshot(candidate::SessionToken,candidate::NetworkTick,
        std::optional<candidate::NetworkTick>,bool issued) noexcept;
    [[nodiscard]] ChallengeAccept accept_snapshot(candidate::SessionToken,candidate::NetworkTick,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult step_active(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool sent_current(std::uint64_t,candidate::NetworkTick,
        std::optional<candidate::NetworkTick>) noexcept;
public:
    // Explicit raw qualification fixture; not trusted provisioning.
    ChallengeListener(candidate::NetworkStatusPort,candidate::CredentialPort,candidate::ApiStatusPort,
        thm::MockModes&,candidate::NetworkTick ttl,candidate::AuthKey seed,
        ChallengeClock=ChallengeClock::supplied) noexcept;
    ChallengeListener(candidate::NetworkStatusPort,PeerProvisionOwner&,candidate::ApiStatusPort,
        thm::MockModes&,candidate::NetworkTick ttl,candidate::AuthKey seed,
        ChallengeClock=ChallengeClock::supplied) noexcept;
    ~ChallengeListener();
    ChallengeListener(ChallengeListener const&)=delete;
    ChallengeListener& operator=(ChallengeListener const&)=delete;
    [[nodiscard]] bool open(candidate::NetworkTick expiry,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::uint16_t port() const noexcept{return port_;}
    [[nodiscard]] ChallengeAccept accept_once(candidate::SessionToken,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick>) noexcept;
    // Trusted caller supplies the independently assigned token once.
    // No accept or watermark consumption during reservation. While reserved,
    // only poll_reserved may drive accept/dispatch; stop abandons the queue.
    [[nodiscard]] bool reserve(candidate::SessionToken,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    // Immutable issuer-bound admission; raw reserve remains a fixture path.
    [[nodiscard]] bool reserve_issued(IssuedLocalRequest const&,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult poll_reserved(std::optional<candidate::NetworkTick>) noexcept;
    void stop() noexcept;
};
// One local issued operation across both endpoints. The caller exclusively
// drives these live owners for this exchange, and both outlive it. Server
// ticks and client ticks remain distinct; no comparison across domains.
// A failed/canceled operation retires its owned server reservation/queue.
class LocalIssuedExchange final {
    friend class LocalIssuedRuntime;
    enum class Phase : std::uint8_t { idle, active, awaiting_reply, terminal };
    ChallengeListener& listener_;
    LocalClientExchange client_;
    std::uint64_t operation_{};
    candidate::NetworkTick server_deadline_{};
    Phase phase_{Phase::idle};
    bool busy_{};
    void fail(std::optional<candidate::NetworkTick> client_now) noexcept;
public:
    LocalIssuedExchange(ChallengeClient& client,ChallengeListener& listener,ChallengeClock clock=ChallengeClock::supplied) noexcept:
        listener_(listener),client_(client,clock){}
    ~LocalIssuedExchange();
    LocalIssuedExchange(LocalIssuedExchange const&)=delete;
    LocalIssuedExchange& operator=(LocalIssuedExchange const&)=delete;
    [[nodiscard]] bool begin(IssuedLocalRequest const&,candidate::NetworkTick server_deadline,
        std::optional<candidate::NetworkTick> server_now,candidate::NetworkTick client_deadline,
        std::optional<candidate::NetworkTick> client_now) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick> server_now,
        std::optional<candidate::NetworkTick> client_now) noexcept;
    void cancel(std::optional<candidate::NetworkTick> client_now) noexcept;
};
// Application-facing non-actuating local service. One serialized owner
// drives the two provision-bound endpoints; both must outlive this service.
// No automatic approval, remote token issuance, retries or heap allocation.
// A successful exchange releases its slot; terminal connection failures
// close the listener and require explicit reconstruction of the endpoints.
class LocalIssuedService final {
    friend class LocalIssuedRuntime;
    ChallengeClient& client_;
    ChallengeListener& listener_;
    std::optional<LocalIssuedExchange> exchange_{};
    bool busy_{};
    const ChallengeClock clock_mode_{ChallengeClock::supplied};
public:
    LocalIssuedService(ChallengeClient& client,ChallengeListener& listener,ChallengeClock clock=ChallengeClock::supplied) noexcept:
        client_(client),listener_(listener),clock_mode_(clock){}
    LocalIssuedService(LocalIssuedService const&)=delete;
    LocalIssuedService& operator=(LocalIssuedService const&)=delete;
    [[nodiscard]] bool begin(candidate::ApiOperation,std::uint64_t mode_generation,
        candidate::NetworkTick server_deadline,std::optional<candidate::NetworkTick> server_now,
        candidate::NetworkTick client_deadline,std::optional<candidate::NetworkTick> client_now,
        bool local_approval) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick> server_now,
        std::optional<candidate::NetworkTick> client_now) noexcept;
    void cancel(std::optional<candidate::NetworkTick> client_now) noexcept;
};
// SDK-compatible, non-actuating local lifetime composition. The external
// provision, network, status, mode and entropy authorities outlive this
// owner. Seeds are copied at construction and the copies erased; no seed
// is retained for restart. A retired runtime must be explicitly rebuilt.
class LocalIssuedRuntime final {
    friend class PlatformIssuedRuntime;
    // Only the platform wrapper combines these same-epoch deadlines.
    [[nodiscard]] std::optional<candidate::NetworkTick> server_cleanup_deadline() const noexcept {
        if(busy_||!running())return {};
        if(service_.exchange_&&service_.exchange_->server_deadline_<listener_.expiry_)
            return service_.exchange_->server_deadline_;
        return listener_.expiry_;
    }
    PlatformEntropy entropy_;
    ChallengeClient client_;
    ChallengeListener listener_;
    LocalIssuedService service_;
    bool started_{},retired_{},busy_{};
    void shutdown() noexcept;
    [[nodiscard]] bool idle_current(std::optional<candidate::NetworkTick> server_now,
        std::optional<candidate::NetworkTick> client_now) noexcept;
public:
    LocalIssuedRuntime(PeerProvisionOwner&,candidate::NetworkStatusPort,candidate::ApiStatusPort,
        thm::MockModes&,candidate::NetworkTick ttl,candidate::AuthKey client_seed,
        candidate::AuthKey server_seed,EntropyAuthorityPort={},ChallengeClock=ChallengeClock::supplied) noexcept;
    LocalIssuedRuntime(LocalIssuedRuntime const&)=delete;
    LocalIssuedRuntime& operator=(LocalIssuedRuntime const&)=delete;
    [[nodiscard]] bool open(candidate::NetworkTick expiry,std::optional<candidate::NetworkTick> server_now,
        std::optional<candidate::NetworkTick> client_now) noexcept;
    [[nodiscard]] bool begin(candidate::ApiOperation,std::uint64_t mode_generation,
        candidate::NetworkTick server_deadline,std::optional<candidate::NetworkTick> server_now,
        candidate::NetworkTick client_deadline,std::optional<candidate::NetworkTick> client_now,
        bool local_approval) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick> server_now,
        std::optional<candidate::NetworkTick> client_now) noexcept;
    // Call while idle to observe live authority loss without issuing an
    // operation or sampling entropy. No idle poll can dispatch a request.
    [[nodiscard]] bool poll_idle(std::optional<candidate::NetworkTick> server_now,
        std::optional<candidate::NetworkTick> client_now) noexcept;
    [[nodiscard]] bool active() const noexcept{return service_.exchange_.has_value();}
    [[nodiscard]] bool running() const noexcept{return started_&&!retired_;}
    void stop() noexcept;
};
// Local SDK entry point with a single boot-local monotonic microsecond
// domain. External provision, network and mode owners must be initialized
// in that same epoch. No public raw tick injection, remote clock mapping
// or implicit lifetime extension. Capture a fresh clock after each admitted
// turn; preserve the operation deadline even after its slot is consumed.
class PlatformIssuedRuntime final {
    LocalIssuedRuntime runtime_;
    candidate::NetworkTick last_{}; // latest real platform observation, including post-work samples
    [[nodiscard]] bool observe(std::optional<candidate::NetworkTick>,std::optional<candidate::NetworkTick> deadline) noexcept;
public:
    PlatformIssuedRuntime(PeerProvisionOwner& issuer,candidate::NetworkStatusPort network,
        candidate::ApiStatusPort status,thm::MockModes& modes,candidate::NetworkTick ttl,
        candidate::AuthKey const& client_seed,candidate::AuthKey const& server_seed,
        EntropyAuthorityPort authority={}) noexcept:
        runtime_(issuer,network,status,modes,ttl,client_seed,server_seed,authority,ChallengeClock::platform){}
    PlatformIssuedRuntime(PlatformIssuedRuntime const&)=delete;
    PlatformIssuedRuntime& operator=(PlatformIssuedRuntime const&)=delete;
    // Absolute expiry is in the local signed credential's time domain.
    [[nodiscard]] bool open_until(candidate::NetworkTick expiry) noexcept;
    // Duration in microseconds; checked exclusive deadline in both roles.
    [[nodiscard]] bool begin_for(candidate::ApiOperation,std::uint64_t mode_generation,
        candidate::NetworkTick duration,bool local_approval) noexcept;
    [[nodiscard]] ChallengeTcpResult step() noexcept;
    [[nodiscard]] bool poll_idle() noexcept;
    [[nodiscard]] bool active() const noexcept{return runtime_.active();}
    [[nodiscard]] bool running() const noexcept{return runtime_.running();}
    // Both endpoints share this boot-local epoch; no provider callback.
    [[nodiscard]] std::optional<candidate::NetworkTick> cleanup_deadline() const noexcept {
        return runtime_.server_cleanup_deadline();
    }
    void stop() noexcept{runtime_.stop();}
};
static_assert(sizeof(PlatformIssuedRuntime)<=sizeof(LocalIssuedRuntime)+sizeof(candidate::NetworkTick));
}
