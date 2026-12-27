#pragma once
#include "thm/maintenance_authority.hpp"
#include "thm/update_lease_session.hpp"
namespace thm::candidate {
// Simulated maintenance transaction: actual intent and safety providers are
// re-read at start and poll. No physical flash backend or execution permit.
class MaintenanceSession final {
    MaintenanceIntentPort modes_;
    MaintenanceAdmissionPort safety_;
    UpdateLeaseSession lease_;
    std::optional<MaintenanceIntent> intent_{};
    std::optional<FlashTicket> ticket_{};
    std::uint64_t consumed_sequence_{};
    [[nodiscard]] bool admissible(MaintenanceIntent,std::optional<Tick>) noexcept;
public:
    MaintenanceSession(MaintenanceIntentPort m,MaintenanceAdmissionPort s,FlashLeasePort storage) noexcept:
        modes_(m),safety_(s),lease_(storage){}
    MaintenanceSession(MaintenanceSession const&)=delete;
    MaintenanceSession& operator=(MaintenanceSession const&)=delete;
    [[nodiscard]] std::optional<FlashTicket> begin(MaintenanceIntent,std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult poll(std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult cancel(std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult complete(FlashTicket,bool,std::optional<Tick>) noexcept;
};
}
