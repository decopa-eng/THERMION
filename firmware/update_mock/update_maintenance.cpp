#include "update_maintenance.hpp"
#include <algorithm>

namespace thm::update_mock {
MaintenanceResult assess_maintenance(MaintenanceContext const& c,
                                    MaintenanceInputs const& inputs) noexcept {
    auto const& s=c.scope;
    auto const& i=s.request.image;
    auto const& t=i.target;
    if(!s.boot_epoch||!s.maintenance_epoch||!s.request.generation||
       i.kind!=ImageKind::application||!t.board||!t.layout||!t.boot||!t.security||
       !i.size||std::all_of(i.digest.begin(),i.digest.end(),[](auto b){return b==0;}))
        return MaintenanceResult::invalid_scope;
    if(c.floor_evidence!=Finding::verified||!c.generation_floor)
        return MaintenanceResult::generation_unavailable;
    if(s.request.generation<=*c.generation_floor)return MaintenanceResult::stale_generation;
    // Distinct fields identify separate expected producers; the witness
    // does not attest their origin, truthful content, or clock provenance.
    auto const evidence=std::array{&inputs.stopped,&inputs.heat_revoked,&inputs.thermal_safe,
                                  &inputs.storage_exclusive,&inputs.config_compatible};
    for(auto const* e:evidence){
        if(e->finding!=Finding::verified)return MaintenanceResult::evidence_unverified;
        if(e->bound!=s)return MaintenanceResult::evidence_scope_mismatch;
        if(e->observed_at>c.now||c.now>=e->valid_until||
           e->observed_at>=e->valid_until)return MaintenanceResult::evidence_time_invalid;
    }
    return MaintenanceResult::fixture_conditions_observed;
}
}
