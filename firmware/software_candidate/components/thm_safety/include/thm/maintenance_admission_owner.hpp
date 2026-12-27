#pragma once
#include "thm/maintenance_authority.hpp"
#include "thm/mock_safety.hpp"
namespace thm::candidate {
struct MaintenanceSafetyEvidence {
    thm::MockSafetyInput safety{};
    thm::MockEvidence heat_authority_revoked{};
    thm::MockEvidence backend_quiescent{};
};
struct MaintenanceSafetySource {
    void* context{};
    std::optional<MaintenanceSafetyEvidence> (*read)(void*) noexcept{};
};
// Actual host safety evaluation is reused. Additional simulated evidence
// must explicitly confirm revocation and quiescence. No hardware permit.
class MaintenanceAdmissionOwner final {
    thm::MockSafety& safety_;
    MaintenanceSafetySource source_;
public:
    MaintenanceAdmissionOwner(thm::MockSafety& safety,MaintenanceSafetySource source) noexcept:safety_(safety),source_(source){}
    MaintenanceAdmissionOwner(MaintenanceAdmissionOwner const&)=delete;
    MaintenanceAdmissionOwner& operator=(MaintenanceAdmissionOwner const&)=delete;
    [[nodiscard]] bool check(MaintenanceIntent,std::optional<Tick>) noexcept;
    [[nodiscard]] MaintenanceAdmissionPort port() & noexcept;
    MaintenanceAdmissionPort port() &&=delete;
};
}
