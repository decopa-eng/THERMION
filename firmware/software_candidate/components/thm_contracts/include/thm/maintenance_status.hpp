#pragma once
#include "thm/maintenance_config.hpp"
namespace thm::candidate {
// Status is a copied observation, never an execution authorization.
enum class MaintenancePhase : std::uint8_t {
    idle, refused, admitted_verified_transfer, draining, lease_released, drained_released,
    selected, running_pending, running_rejected, confirmed, rolled_back, unknown
};
struct MaintenanceStatus {
    MaintenancePhase phase{MaintenancePhase::idle};
    std::optional<UpdateRequest> request{};
    std::optional<FlashTicket> ticket{};
    std::optional<Tick> evaluated_at{};
    std::optional<BootIdentity> running{};
};
struct MaintenanceStatusPort {
    void* context{};
    MaintenanceStatus (*read)(void*,std::optional<Tick>) noexcept{};
    [[nodiscard]] MaintenanceStatus current(std::optional<Tick> now) const noexcept {
        return context&&read?read(context,now):MaintenanceStatus{MaintenancePhase::unknown,{},{},now,{}};
    }
};
struct SelectionEvidence {
    FlashTicket ticket{};
    CandidateImage image{};
    Tick observed_at{};
};
struct SelectionEvidencePort {
    void* context{};
    std::optional<SelectionEvidence> (*read)(void*) noexcept{};
};
}
