#pragma once
#include "web_provider.hpp"
#include "web_preview_request.hpp"
#include "platform_clock.hpp"
#include <array>
#include <limits>
namespace thm::qualification {
// SDK Linux / POSIX qualification only. The trusted serialized fixture owns
// admission. Canonical intake has an explicit serialized scope authority. The
// intake below is fixture-only; no external transport, radio or product
// admission here.
struct LinuxPreviewAdmission {
    void* context{};
    bool (*check)(void*) noexcept{};
};
// One authority per serialized local qualification domain. It outlives
// all accepted witnesses and stale events; never recreate it without
// quiescence or the preserved high-water value. No global registry.
class LinuxPreviewScopeAuthority final {
    friend class LinuxPreviewAccepted;
    std::uint64_t high_water_;
    [[nodiscard]] std::optional<WebTransferScope> issue() noexcept;
public:
    explicit LinuxPreviewScopeAuthority(std::uint64_t high_water=0) noexcept:high_water_(high_water){}
    LinuxPreviewScopeAuthority(LinuxPreviewScopeAuthority const&)=delete;
    LinuxPreviewScopeAuthority& operator=(LinuxPreviewScopeAuthority const&)=delete;
    LinuxPreviewScopeAuthority(LinuxPreviewScopeAuthority&&)=delete;
    LinuxPreviewScopeAuthority& operator=(LinuxPreviewScopeAuthority&&)=delete;
    [[nodiscard]] std::uint64_t high_water() const noexcept{return high_water_;}
};
// Unforgeable move-only witness from one actual nonblocking accept on a
// owned serialized local IPv4 TCP listener. Never exposes the fd.
// The witness can only be minted by LinuxPreviewListener.
struct LinuxPreviewAcceptResult;
class LinuxPreviewAccepted final {
    friend class LinuxWebPreview;
    friend class LinuxPreviewListener;
    int fd_{-1};
    candidate::NetworkTick accepted_at_{},observed_at_{};
    WebTransferScope scope_{};
    explicit LinuxPreviewAccepted(int fd,candidate::NetworkTick accepted_at) noexcept
        :fd_(fd),accepted_at_(accepted_at){}
    [[nodiscard]] static LinuxPreviewAcceptResult accept_once(int listener, LinuxPreviewScopeAuthority&) noexcept;
public:
    ~LinuxPreviewAccepted() noexcept;
    LinuxPreviewAccepted(LinuxPreviewAccepted const&)=delete;
    LinuxPreviewAccepted& operator=(LinuxPreviewAccepted const&)=delete;
    LinuxPreviewAccepted(LinuxPreviewAccepted&&) noexcept;
    LinuxPreviewAccepted& operator=(LinuxPreviewAccepted&&)=delete;
    [[nodiscard]] bool valid() const noexcept{return fd_>=0;}
    [[nodiscard]] WebTransferScope scope() const noexcept{return valid()?scope_:WebTransferScope{};}
};
// Distinguish idle transport from an unusable listener or failed acceptance.
// Only waiting is a retryable no-progress observation. A transferred witness
// exists exclusively in the accepted result.
enum class LinuxPreviewAcceptState : std::uint8_t { waiting, accepted, retired, faulted, exhausted };
struct LinuxPreviewAcceptResult {
    LinuxPreviewAcceptState state{LinuxPreviewAcceptState::faulted};
    std::optional<LinuxPreviewAccepted> witness{};
};
// Unique serialized listener owner for the local qualification path.
// No caller-supplied address or descriptor. The public port is only the
// actual ephemeral IPv4 loopback endpoint. Accepted witnesses own a
// separate fd; close/destruction never looks up or reuses a descriptor.
class LinuxPreviewListener final {
    friend class LinuxPreviewService;
    int fd_{-1};
    std::uint16_t port_{};
    WebCleanup cleanup_{WebCleanup::unbound};
    [[nodiscard]] bool ready_hint() const noexcept;
public:
    LinuxPreviewListener() noexcept;
    ~LinuxPreviewListener() noexcept;
    LinuxPreviewListener(LinuxPreviewListener const&)=delete;
    LinuxPreviewListener& operator=(LinuxPreviewListener const&)=delete;
    LinuxPreviewListener(LinuxPreviewListener&&)=delete;
    LinuxPreviewListener& operator=(LinuxPreviewListener&&)=delete;
    [[nodiscard]] bool valid() const noexcept{return fd_>=0&&port_!=0;}
    [[nodiscard]] std::uint16_t port() const noexcept{return valid()?port_:0;}
    [[nodiscard]] LinuxPreviewAcceptResult accept_once(LinuxPreviewScopeAuthority&) noexcept;
    WebCleanup close() noexcept;
    [[nodiscard]] WebCleanup cleanup() const noexcept{return cleanup_;}
};
class LinuxWebPreview final {
    friend class LinuxPreviewService;
    int fd_{-1};
    const WebTransferScope scope_;
    const WebTransferBudget budget_;
    const LinuxPreviewAdmission admission_;
    candidate::NetworkTick start_{},last_{},progress_{};
    // One extra byte detects overflow without an unbounded read or peek.
    static constexpr std::size_t request_limit=web_preview_request_limit;
    std::array<char,request_limit+1> request_{};
    std::size_t request_size_{};
    bool intake_{},admission_denied_{};
    WebLifecycleEnd unbound_end_{WebLifecycleEnd::faulted};
    WebCleanup unbound_cleanup_{WebCleanup::unbound};
    std::optional<WebPreviewProvider> provider_{};
    std::optional<WebPreviewTransport> transport_{};
    [[nodiscard]] std::optional<candidate::NetworkTick> sample() noexcept;
    [[nodiscard]] bool within(std::optional<candidate::NetworkTick>,candidate::NetworkTick) const noexcept;
    [[nodiscard]] WebProviderRelease release() noexcept;
    [[nodiscard]] bool initialize(candidate::NetworkTick origin,
        candidate::NetworkTick floor) noexcept;
    void bind(WebPreviewPlan const&) noexcept;
    void retire(WebLifecycleEnd) noexcept;
    [[nodiscard]] WebStep receive() noexcept;
    // Clock-only check after trusted owner admission; may close but cannot
    // receive, send, accept or renew the original progress epoch.
    [[nodiscard]] bool retire_if_due() noexcept;
    [[nodiscard]] candidate::NetworkTick limit_wake(candidate::NetworkTick) const noexcept;
    [[nodiscard]] bool ready_hint() const noexcept;
    static bool valid_now(void*,WebTransferScope) noexcept;
    static WebRawWrite send(void*,WebTransferScope,std::span<std::byte const>) noexcept;
    static WebProviderRelease close(void*,WebTransferScope,WebClose) noexcept;
public:
    // Serialized local qualification only: consume exactly one canonical
    // EOF-framed request from the transferred TCP owner. The peer must
    // half-close its write side; this is not a general browser listener.
    LinuxWebPreview(LinuxPreviewAccepted&&,WebTransferBudget,
        LinuxPreviewAdmission) noexcept;
    ~LinuxWebPreview() noexcept;
    LinuxWebPreview(LinuxWebPreview const&)=delete;
    LinuxWebPreview& operator=(LinuxWebPreview const&)=delete;
    LinuxWebPreview(LinuxWebPreview&&)=delete;
    LinuxWebPreview& operator=(LinuxWebPreview&&)=delete;
    [[nodiscard]] bool ready() const noexcept{return fd_>=0&&(intake_||transport_.has_value());}
    // Read-only phase observation; a response is never bound before EOF intake.
    [[nodiscard]] bool intake_pending() const noexcept{return ready()&&intake_;}
    [[nodiscard]] WebStep step(WebTransferScope) noexcept;
    void cancel(WebTransferScope) noexcept;
    [[nodiscard]] WebLifecycleEnd end() const noexcept {
        return transport_?transport_->end():unbound_end_;
    }
    [[nodiscard]] WebCleanup cleanup() const noexcept {
        return transport_?transport_->cleanup():unbound_cleanup_;
    }
    [[nodiscard]] std::size_t acknowledged() const noexcept {
        return transport_?transport_->acknowledged():0;
    }
};
// Single-slot, explicitly owned local qualification service. All operations
// are serialized and nonreentrant; the authority and admission context
// outlive the service. No listener opens before fresh admission.
enum class LinuxPreviewServiceStep : std::uint8_t { waiting, accepted, progressed, finished, stopped, faulted };
struct LinuxPreviewServiceObservation {
    LinuxPreviewServiceStep step{LinuxPreviewServiceStep::faulted};
    WebTransferScope scope{};
    WebLifecycleEnd end{WebLifecycleEnd::none};
    WebCleanup cleanup{WebCleanup::unbound};
    std::size_t acknowledged{};
};
class LinuxPreviewService final {
    friend class LinuxPreviewOwnerRuntime;
    LinuxPreviewScopeAuthority& authority_;
    const WebTransferBudget budget_;
    const LinuxPreviewAdmission admission_;
    std::optional<LinuxPreviewListener> listener_{};
    std::optional<LinuxWebPreview> active_{};
    WebTransferScope scope_{};
    bool faulted_{};
    [[nodiscard]] bool admitted() const noexcept;
    // Guard-only turn: no accept or response I/O. Admission denial retires
    // the listener and active owner immediately, including on priority work.
    [[nodiscard]] LinuxPreviewServiceObservation check_admission() noexcept;
    [[nodiscard]] LinuxPreviewServiceObservation finish_active() noexcept;
    [[nodiscard]] LinuxPreviewServiceObservation finish_checked_active() noexcept;
    [[nodiscard]] LinuxPreviewServiceObservation priority_guard() noexcept;
    // Known permanent idle exhaustion needs no descriptor polling or
    // ordinary polling delay. Like readiness, it only shortens a wait;
    // the trusted owner still dispatches before any retirement.
    [[nodiscard]] bool wake_now_hint() const noexcept {
        if(active_)return active_->ready_hint();
        return authority_.high_water()==std::numeric_limits<std::uint64_t>::max()||
            (listener_&&listener_->ready_hint());
    }
    [[nodiscard]] candidate::NetworkTick limit_wake(candidate::NetworkTick upper) const noexcept {
        return active_?active_->limit_wake(upper):upper;
    }
    LinuxPreviewServiceObservation retire(bool fault) noexcept;
public:
    LinuxPreviewService(LinuxPreviewScopeAuthority&,WebTransferBudget,LinuxPreviewAdmission) noexcept;
    ~LinuxPreviewService() noexcept;
    LinuxPreviewService(LinuxPreviewService const&)=delete;
    LinuxPreviewService& operator=(LinuxPreviewService const&)=delete;
    LinuxPreviewService(LinuxPreviewService&&)=delete;
    LinuxPreviewService& operator=(LinuxPreviewService&&)=delete;
    [[nodiscard]] bool open() const noexcept{return listener_&&listener_->valid();}
    [[nodiscard]] std::uint16_t port() const noexcept{return open()?listener_->port():0;}
    [[nodiscard]] bool active() const noexcept{return active_.has_value();}
    [[nodiscard]] WebCleanup listener_cleanup() const noexcept{return listener_?listener_->cleanup():WebCleanup::unbound;}
    // One accept or one existing connection step, not both. Terminal
    // response observes exact scope and release before allowing another.
    [[nodiscard]] LinuxPreviewServiceObservation advance() noexcept;
    // Idempotent: stop listening first, then retire the sole active response.
    LinuxPreviewServiceObservation stop() noexcept {return retire(false);}
};
// The trusted serialized selected-owner dispatcher runs before any web
// progress. Local priority work allows only web admission/time/cleanup, STOP or retirement
// permanently retires the web service. The optional trusted wait adapter
// merges a finite local wake with the owner notification wait. No new task.
enum class LinuxPreviewOwnerTurn : std::uint8_t { idle, priority, stop, retired };
struct LinuxPreviewOwnerPort {
    void* context{};
    LinuxPreviewOwnerTurn (*dispatch)(void*) noexcept{};
    bool (*admit)(void*) noexcept{};
    LinuxPreviewOwnerTurn (*wait_until)(void*,candidate::NetworkTick) noexcept{};
};
struct LinuxPreviewOwnerObservation {
    LinuxPreviewOwnerTurn owner{LinuxPreviewOwnerTurn::retired};
    LinuxPreviewServiceObservation web{};
};
class LinuxPreviewOwnerRuntime final {
    const LinuxPreviewOwnerPort port_;
    LinuxPreviewService service_;
    [[nodiscard]] LinuxPreviewOwnerObservation handle(LinuxPreviewOwnerTurn) noexcept;
public:
    LinuxPreviewOwnerRuntime(LinuxPreviewScopeAuthority& authority,WebTransferBudget budget,
        LinuxPreviewOwnerPort port) noexcept:
        port_(port),service_(authority,budget,{port.context,port.dispatch?port.admit:nullptr}){}
    LinuxPreviewOwnerRuntime(LinuxPreviewOwnerRuntime const&)=delete;
    LinuxPreviewOwnerRuntime& operator=(LinuxPreviewOwnerRuntime const&)=delete;
    LinuxPreviewOwnerRuntime(LinuxPreviewOwnerRuntime&&)=delete;
    LinuxPreviewOwnerRuntime& operator=(LinuxPreviewOwnerRuntime&&)=delete;
    [[nodiscard]] bool open() const noexcept{return service_.open();}
    [[nodiscard]] bool active() const noexcept{return service_.active();}
    [[nodiscard]] std::uint16_t port() const noexcept{return service_.port();}
    [[nodiscard]] WebCleanup listener_cleanup() const noexcept{return service_.listener_cleanup();}
    [[nodiscard]] LinuxPreviewOwnerObservation advance() noexcept;
    // Caller supplies a finite polling cadence in monotonic microseconds.
    // The earlier active deadline cannot be replaced by the polling wake.
    // A zero-time observation of the owned descriptor may shorten the
    // wait; it never admits I/O before trusted dispatch. No asynchronous
    // socket notification or hard latency is assumed.
    [[nodiscard]] LinuxPreviewOwnerObservation wait_advance(candidate::NetworkTick poll) noexcept;
};
}
