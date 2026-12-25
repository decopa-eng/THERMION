#pragma once
#include "web_lifecycle.hpp"
#include <optional>
namespace thm {
// Host-only synchronous, serialized transport seam. No sockets, raw HTTP
// parser, clock, authentication provider or device commands. Port callbacks
// must be nonblocking, nonreentrant, noexcept, scoped and valid for the entire
// owner lifetime. No retained spans or asynchronous completions. A fresh
// observation must describe the same live request before each step.
inline constexpr unsigned web_transport_revision=1;
enum class WebIo : std::uint8_t { committed, blocked, failed };
struct WebBodyWrite {
    WebIo result{WebIo::failed};
    std::size_t bytes{};
};
enum class WebClose : std::uint8_t { completed, aborted };
struct WebTransportPort {
    void* context{};
    // committed = all headers committed, blocked = no header bytes committed.
    // Partial/uncertain header commitment must return failed.
    WebIo (*headers)(void*,WebTransferScope,WebPreviewPlan const&) noexcept{};
    // committed = positive locally accepted bytes; blocked = zero bytes.
    // Failed/ambiguous writes terminate; never retry an uncertain write.
    WebBodyWrite (*body)(void*,WebTransferScope,std::span<std::uint8_t const>) noexcept{};
    bool (*close)(void*,WebTransferScope,WebClose) noexcept{};
};
enum class WebCleanup : std::uint8_t { unbound, pending, released, failed };
enum class WebStep : std::uint8_t { ignored, progressed, blocked, terminal };
class WebPreviewTransport final {
    WebTransportPort port_;
    WebPreviewPlan plan_;
    WebTransferScope scope_;
    WebTransferBudget budget_;
    std::uint64_t start_,last_;
    std::optional<WebPreviewLifecycle> lifecycle_{};
    WebLifecycleEnd end_{WebLifecycleEnd::none};
    WebCleanup cleanup_{WebCleanup::unbound};
    void finish(WebLifecycleEnd end) noexcept;
    [[nodiscard]] bool validate(WebTransferObservation const& observation) noexcept;
public:
    // A valid binding (nonzero scope and all callbacks) transfers cleanup
    // responsibility for one already allocated response scope. Invalid binding
    // does not acquire ownership; caller must release its own resources.
    explicit WebPreviewTransport(WebTransportPort port,WebPreviewPlan const& plan,
        WebTransferObservation const& initial,WebTransferBudget budget) noexcept;
    ~WebPreviewTransport() noexcept;
    WebPreviewTransport(WebPreviewTransport const&)=delete;
    WebPreviewTransport& operator=(WebPreviewTransport const&)=delete;
    WebPreviewTransport(WebPreviewTransport&&)=delete;
    WebPreviewTransport& operator=(WebPreviewTransport&&)=delete;
    [[nodiscard]] WebLifecycleEnd end() const noexcept {return end_;}
    [[nodiscard]] WebCleanup cleanup() const noexcept {return cleanup_;}
    // Accepted local bytes only; not proof of peer delivery.
    [[nodiscard]] std::size_t acknowledged() const noexcept {
        return lifecycle_?lifecycle_->acknowledged():0U;
    }
    // At most one header/body callback per step, plus terminal close if needed.
    [[nodiscard]] WebStep step(WebTransferObservation const& observation) noexcept;
    void cancel(WebTransferScope scope) noexcept;
};
}
