#pragma once
#include "web_response.hpp"
namespace thm {
// One response, serialized adapter calls, no socket or header transmission.
// Admission must be freshly established by the adapter at each operation.
// A borrowed immutable span cannot be revoked: discard it on cancellation.
// Tickets correlate offers only within this instance; never reuse an instance
// or route another connection's completion to it.
inline constexpr unsigned web_transfer_revision=1;
enum class WebHeaderCommit : std::uint8_t { unconfirmed, confirmed };
enum class WebTransferPhase : std::uint8_t { ready, offered, complete, cancelled, faulted };
struct WebTransferOffer {
    std::uint32_t ticket{};
    std::span<std::uint8_t const> bytes{};
};
class WebPreviewTransfer final {
    WebPreviewPlan plan_;
    std::size_t offset_{},pending_{};
    std::uint32_t ticket_{};
    WebTransferPhase phase_{WebTransferPhase::faulted};
    [[nodiscard]] bool active() const noexcept;
    [[nodiscard]] bool admit(WebAdmission admission) noexcept;
    void fault() noexcept;
public:
    explicit WebPreviewTransfer(WebPreviewPlan const& plan,WebHeaderCommit headers,
                                WebAdmission admission) noexcept;
    WebPreviewTransfer(WebPreviewTransfer const&)=delete;
    WebPreviewTransfer& operator=(WebPreviewTransfer const&)=delete;
    WebPreviewTransfer(WebPreviewTransfer&&)=delete;
    WebPreviewTransfer& operator=(WebPreviewTransfer&&)=delete;
    [[nodiscard]] WebTransferPhase phase() const noexcept { return phase_; }
    // Count acknowledged bytes, not peer delivery or TCP acknowledgement.
    [[nodiscard]] std::size_t acknowledged() const noexcept { return offset_; }
    [[nodiscard]] WebTransferOffer offer(WebAdmission admission,std::size_t requested) noexcept;
    // Zero bytes is backpressure; partial writes advance only by actual bytes.
    // Invalid or stale completion faults this instance. A real adapter must
    // enforce deadlines, abort, and release its own transport resources.
    [[nodiscard]] bool acknowledge(WebAdmission admission,std::uint32_t ticket,
                                   std::size_t written) noexcept;
    void cancel() noexcept;
};
}
