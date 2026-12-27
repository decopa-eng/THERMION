#include "thm/maintenance_admission_owner.hpp"
namespace thm::candidate {
bool MaintenanceAdmissionOwner::check(MaintenanceIntent t,std::optional<Tick> now) noexcept {
    auto e=source_.context&&source_.read?source_.read(source_.context):std::nullopt;
    // Missing or mismatched sample still reaches the actual safety owner;
    // never preserve a prior clean safety decision as admission.
    thm::MockSafetyInput input=e?e->safety:thm::MockSafetyInput{};
    if(!e||input.now!=now)input.now.reset();
    auto d=safety_.evaluate(input);
    return e&&now&&t.sequence&&t.mode_generation&&t.config_generation&&*now<t.expiry&&
        input.now==now&&input.config_generation==t.config_generation&&
        input.authority_generation==t.mode_generation&&d.stop_asserted&&
        !d.current&&!d.latched&&d.inhibited()&&
        e->heat_authority_revoked==thm::MockEvidence::satisfied&&
        e->backend_quiescent==thm::MockEvidence::satisfied;
}
MaintenanceAdmissionPort MaintenanceAdmissionOwner::port() & noexcept {
    return {this,[](void* p,MaintenanceIntent t,std::optional<Tick> now) noexcept {
        return static_cast<MaintenanceAdmissionOwner*>(p)->check(t,now);
    }};
}
}
