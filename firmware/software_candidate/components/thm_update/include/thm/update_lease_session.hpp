#pragma once
#include "thm/flash_lease.hpp"
namespace thm::candidate {
// Borrowed storage service; no actual flash API. Backend completion must
// attest quiescence before the lease is released. No auto-release on teardown.
class UpdateLeaseSession final {
    FlashLeasePort storage_;
    std::optional<FlashTicket> ticket_{};
public:
    explicit UpdateLeaseSession(FlashLeasePort storage) noexcept:storage_(storage){}
    UpdateLeaseSession(UpdateLeaseSession const&)=delete;
    UpdateLeaseSession& operator=(UpdateLeaseSession const&)=delete;
    [[nodiscard]] std::optional<FlashTicket> begin(Tick expiry,std::optional<Tick> now) noexcept;
    [[nodiscard]] LeaseResult status(std::optional<Tick> now) noexcept;
    [[nodiscard]] LeaseResult interrupt(std::optional<Tick> now) noexcept;
    [[nodiscard]] LeaseResult complete(FlashTicket callback_ticket,bool backend_quiescent,std::optional<Tick> now) noexcept;
};
}
