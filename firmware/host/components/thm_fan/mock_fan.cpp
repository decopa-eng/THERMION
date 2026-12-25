#include "thm/mock_fan.hpp"
namespace thm {
FanIntentView MockFan::evaluate(ThermalMockContext const& c,
                               ProtectiveCoolingAssessment const& p,
                               std::optional<Tick> protective_now) const noexcept {
    using D=IntentDisposition;
    using P=CoolingDisposition;
    FanIntentView out{};
    // Protective assessment does not depend on user mode, user authority,
    // the user STOP flag, user fault latch, or gate context availability.
    if(valid_identity(expected_) && protective_now && p.evaluated_at==protective_now &&
       p.config==expected_.config && p.epoch==expected_.epoch &&
       p.thermal_basis==MockEvidence::satisfied) {
        if(p.need==CoolingNeed::not_required_mock) {
            out.observed_need=p.need;
            out.protective=P::not_required_mock;
        } else if(p.need==CoolingNeed::required_mock) {
            out.observed_need=p.need;
            out.protective=p.power==MockEvidence::satisfied &&
                p.fault_compatibility==MockEvidence::satisfied ?
                P::recorded_denied:P::prerequisites_missing;
        }
    }
    if(!current_context(expected_,c)) return out;
    if(c.mode.stop_asserted()) out.user=D::stopped;
    else if(c.safety.current!=0 || c.safety.latched!=0) out.user=D::safety_inhibited;
    else if(!active_mode(c) || c.mode.intent!=MockIntent::user_fan) out.user=D::mode_ineligible;
    else if(c.cooling!=MockEvidence::satisfied || c.protection!=MockEvidence::satisfied)
        out.user=D::prerequisites_missing;
    else if(c.gate.reason!=MockGateReason::no_permit) out.user=D::boundary_denied;
    else out.user=D::recorded_denied;
    return out;
}
}
