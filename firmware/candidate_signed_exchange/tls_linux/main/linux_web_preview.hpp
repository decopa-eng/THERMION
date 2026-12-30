#pragma once
#include "web_provider.hpp"
#include "platform_clock.hpp"
#include <array>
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
class LinuxPreviewAccepted final {
    friend class LinuxWebPreview;
    friend class LinuxPreviewListener;
    int fd_{-1};
    candidate::NetworkTick accepted_at_{},observed_at_{};
    WebTransferScope scope_{};
    explicit LinuxPreviewAccepted(int fd,candidate::NetworkTick accepted_at) noexcept
        :fd_(fd),accepted_at_(accepted_at){}
    [[nodiscard]] static std::optional<LinuxPreviewAccepted> accept_once(int listener, LinuxPreviewScopeAuthority&) noexcept;
public:
    ~LinuxPreviewAccepted() noexcept;
    LinuxPreviewAccepted(LinuxPreviewAccepted const&)=delete;
    LinuxPreviewAccepted& operator=(LinuxPreviewAccepted const&)=delete;
    LinuxPreviewAccepted(LinuxPreviewAccepted&&) noexcept;
    LinuxPreviewAccepted& operator=(LinuxPreviewAccepted&&)=delete;
    [[nodiscard]] bool valid() const noexcept{return fd_>=0;}
    [[nodiscard]] WebTransferScope scope() const noexcept{return valid()?scope_:WebTransferScope{};}
};
// Unique serialized listener owner for the local qualification path.
// No caller-supplied address or descriptor. The public port is only the
// actual ephemeral IPv4 loopback endpoint. Accepted witnesses own a
// separate fd; close/destruction never looks up or reuses a descriptor.
class LinuxPreviewListener final {
    int fd_{-1};
    std::uint16_t port_{};
public:
    LinuxPreviewListener() noexcept;
    ~LinuxPreviewListener() noexcept;
    LinuxPreviewListener(LinuxPreviewListener const&)=delete;
    LinuxPreviewListener& operator=(LinuxPreviewListener const&)=delete;
    LinuxPreviewListener(LinuxPreviewListener&&)=delete;
    LinuxPreviewListener& operator=(LinuxPreviewListener&&)=delete;
    [[nodiscard]] bool valid() const noexcept{return fd_>=0&&port_!=0;}
    [[nodiscard]] std::uint16_t port() const noexcept{return valid()?port_:0;}
    [[nodiscard]] std::optional<LinuxPreviewAccepted> accept_once(LinuxPreviewScopeAuthority&) noexcept;
    void close() noexcept;
};
class LinuxWebPreview final {
    int fd_{-1};
    const WebTransferScope scope_;
    const WebTransferBudget budget_;
    const LinuxPreviewAdmission admission_;
    candidate::NetworkTick start_{},last_{},progress_{};
    // One extra byte detects overflow without an unbounded read or peek.
    static constexpr std::size_t request_limit=256;
    std::array<char,request_limit+1> request_{};
    std::size_t request_size_{};
    bool intake_{};
    WebLifecycleEnd unbound_end_{WebLifecycleEnd::faulted};
    WebCleanup unbound_cleanup_{WebCleanup::unbound};
    std::optional<WebPreviewProvider> provider_{};
    std::optional<WebPreviewTransport> transport_{};
    [[nodiscard]] std::optional<candidate::NetworkTick> sample() noexcept;
    [[nodiscard]] bool within(std::optional<candidate::NetworkTick>,candidate::NetworkTick) const noexcept;
    [[nodiscard]] WebProviderRelease release() noexcept;
    [[nodiscard]] bool initialize(std::optional<candidate::NetworkTick> origin={},
        std::optional<candidate::NetworkTick> floor={}) noexcept;
    void bind(WebPreviewPlan const&) noexcept;
    void retire(WebLifecycleEnd) noexcept;
    [[nodiscard]] WebStep receive() noexcept;
    static bool valid_now(void*,WebTransferScope) noexcept;
    static WebRawWrite send(void*,WebTransferScope,std::span<std::byte const>) noexcept;
    static WebProviderRelease close(void*,WebTransferScope,WebClose) noexcept;
public:
    // Transfer the sole descriptor even on refusal; caller's fd becomes -1.
    // No descriptor aliases or asynchronous callbacks may survive transfer.
    // One object, one request, one scope, no rebinding or retry of close.
    LinuxWebPreview(int& owned_fd,WebTransferScope,WebTransferBudget,
        WebPreviewPlan const&,LinuxPreviewAdmission) noexcept;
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
}
