#pragma once
#include "web_transfer.hpp"
namespace thm {
// Host-only serialized lifecycle guard. The adapter owns generation allocation,
// the monotonic clock, fresh authorization, actual I/O and resource teardown.
// Scope must be unique across outstanding and delayed callbacks; never reuse it.
inline constexpr unsigned web_lifecycle_revision=2;
struct WebTransferScope {
    std::uint64_t connection{},request{};
    constexpr bool operator==(WebTransferScope const&) const noexcept=default;
};
struct WebTransferObservation {
    WebTransferScope scope{};
    std::uint64_t now{};
    WebAdmission admission{WebAdmission::denied};
};
// Same monotonic tick domain; no unit or product timeout is imposed here.
struct WebTransferBudget {
    std::uint64_t lifetime{},idle{};
};
enum class WebLifecycleEnd : std::uint8_t {
    none, complete, cancelled, faulted, lifetime_expired, idle_expired
};
struct WebScopedOffer {
    WebTransferScope scope{};
    WebTransferOffer offer{};
};
class WebPreviewLifecycle final {
    WebPreviewTransfer transfer_;
    WebTransferScope scope_;
    WebTransferBudget budget_;
    std::uint64_t start_,last_,progress_;
    WebLifecycleEnd end_{WebLifecycleEnd::none};
    void finish(WebLifecycleEnd reason) noexcept;
    void reconcile() noexcept;
    [[nodiscard]] bool validate(WebTransferObservation const& observation) noexcept;
public:
    explicit WebPreviewLifecycle(WebPreviewPlan const& plan,WebHeaderCommit headers,
        WebTransferObservation const& initial,WebTransferBudget budget) noexcept;
    WebPreviewLifecycle(WebPreviewLifecycle const&)=delete;
    WebPreviewLifecycle& operator=(WebPreviewLifecycle const&)=delete;
    WebPreviewLifecycle(WebPreviewLifecycle&&)=delete;
    WebPreviewLifecycle& operator=(WebPreviewLifecycle&&)=delete;
    [[nodiscard]] WebLifecycleEnd end() const noexcept { return end_; }
    [[nodiscard]] std::size_t acknowledged() const noexcept { return transfer_.acknowledged(); }
    // False for a foreign scope or terminal lifecycle. Foreign observations
    // have no effect; the owner must still poll its own scope.
    [[nodiscard]] bool poll(WebTransferObservation const& observation) noexcept;
    [[nodiscard]] WebScopedOffer offer(WebTransferObservation const& observation,std::size_t requested) noexcept;
    [[nodiscard]] bool acknowledge(WebTransferObservation const& observation,std::uint32_t ticket,
                                   std::size_t written) noexcept;
    void cancel(WebTransferScope scope) noexcept;
};
}
