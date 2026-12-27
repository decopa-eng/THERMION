#pragma once
#include "thm/flash_lease.hpp"
namespace thm::candidate {
// Serialized software resource ownership only, not electrical/thermal permission.
// A revoked or expired operation must drain before another lease is granted.
class FlashLeaseOwner final {
    LeaseState state_{LeaseState::idle};
    std::optional<Tick> last_time_{};
    std::optional<FlashTicket> ticket_{};
    Tick expiry_{};
    std::uint64_t last_sequence_{};
    bool observe(std::optional<Tick>) noexcept;
public:
    FlashLeaseOwner() noexcept=default;
    FlashLeaseOwner(FlashLeaseOwner const&)=delete;
    FlashLeaseOwner& operator=(FlashLeaseOwner const&)=delete;
    [[nodiscard]] LeaseState state() const noexcept{return state_;}
    [[nodiscard]] std::optional<FlashTicket> acquire(Tick expiry,std::optional<Tick> now) noexcept;
    [[nodiscard]] LeaseResult check(FlashTicket,std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult cancel(FlashTicket,std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult complete(FlashTicket,bool backend_quiescent,std::optional<Tick>) noexcept;
    [[nodiscard]] FlashLeasePort port() & noexcept;
    FlashLeasePort port() &&=delete;
};
}
