#pragma once
#include "sdk_async_terminal_report.hpp"
namespace thm::qualification {
enum class SdkAsyncPreviewTurn : std::uint8_t { idle, priority, retired, foreign, owner_terminal };
// Local, serialized upper task disposition. Neither "released" nor a
// terminal refusal permits task/slot reuse, joining, or physical admission.
enum class SdkAsyncCleanupHandoff : std::uint8_t {
    not_applicable, worker_pending, final_ticket_pending, released, unresolved_ticket, uncertain
};
struct SdkAsyncPreviewTurnResult {
    SdkAsyncPreviewTurn turn{SdkAsyncPreviewTurn::foreign};
    SdkAsyncCleanupHandoff cleanup{SdkAsyncCleanupHandoff::not_applicable};
    [[nodiscard]] constexpr bool needs_cleanup_turn() const noexcept {
        return (turn==SdkAsyncPreviewTurn::retired||turn==SdkAsyncPreviewTurn::owner_terminal)&&
            (cleanup==SdkAsyncCleanupHandoff::worker_pending||
             cleanup==SdkAsyncCleanupHandoff::final_ticket_pending);
    }
    bool operator==(SdkAsyncPreviewTurnResult const&) const noexcept=default;
};
// A ready/rejected exact publication may still be outstanding until the
// owner consumes/acknowledges it. After terminal worker observation, one
// unsuccessful exact drain is an unresolved outcome, never a retry loop.
[[nodiscard]] constexpr SdkAsyncCleanupHandoff sdk_async_cleanup_handoff(
    SdkAsyncWorkerDisposition worker,AsyncPreviewTicketDisposition ticket,
    bool outstanding,bool final_observed) noexcept {
    using H=SdkAsyncCleanupHandoff;
    using W=SdkAsyncWorkerDisposition;
    using T=AsyncPreviewTicketDisposition;
    if(worker==W::pending)return H::worker_pending;
    if(worker!=W::released&&worker!=W::uncertain)return H::uncertain;
    if(outstanding)return final_observed?H::unresolved_ticket:H::final_ticket_pending;
    if(ticket==T::pending)return H::unresolved_ticket;
    if(ticket!=T::none&&ticket!=T::drained)return H::uncertain;
    return worker==W::released?H::released:H::uncertain;
}
}
