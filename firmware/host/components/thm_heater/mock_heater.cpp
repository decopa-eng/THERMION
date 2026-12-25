#include "thm/mock_heater.hpp"
namespace thm {
HeaterIntentView MockHeater::evaluate(ThermalMockContext const& c) const noexcept {
    using D=IntentDisposition;
    if(!current_context(expected_,c)) return {D::invalid_context,{}};
    if(c.mode.stop_asserted()) return {D::stopped,{}};
    if(c.safety.current!=0 || c.safety.latched!=0) return {D::safety_inhibited,{}};
    if(!active_mode(c)) return {D::mode_ineligible,{}};
    switch(c.mode.intent) {
    case MockIntent::manual_heat: case MockIntent::local_auto: case MockIntent::drying: break;
    default:return {D::mode_ineligible,{}};
    }
    if(c.cooling!=MockEvidence::satisfied || c.protection!=MockEvidence::satisfied)
        return {D::prerequisites_missing,{}};
    if(c.gate.reason!=MockGateReason::no_permit) return {D::boundary_denied,{}};
    // Record only the observed label. There is no power request or permit.
    return {D::recorded_denied,c.mode.intent};
}
}
