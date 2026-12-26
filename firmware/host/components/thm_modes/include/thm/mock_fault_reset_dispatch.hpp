#pragma once
#include "thm/mock_modes.hpp"
#include "thm/fault_reset_request_contracts.hpp"
namespace thm {
// STOP must already be asserted. Observe readiness conservatively with
// safety_clear=false; a readiness edge retires the old request generation.
// No implicit authorization from successful acknowledgement.
[[nodiscard]] inline MockAcknowledge dispatch_mock_fault_reset(
    MockModes& modes,MockFaultResetPort port,ClockPort clock,
    MockFaultResetRequest const& request,bool local_source_available) noexcept {
    auto const now=clock.now();
    auto const before=modes.view();
    if(!valid_mock_fault_reset(request,now)||!local_source_available||
       before.terminal||!before.stop_asserted()||before.generation!=request.generation)
        return MockAcknowledge::refused;
    auto const current=modes.observe({now,request.config,true,false});
    if(current.terminal||current.ready||!current.stop_asserted()||
       current.generation!=request.generation)return MockAcknowledge::refused;
    auto const result=port.send(request,*now);
    if(result!=MockAcknowledge::cleared_without_rearm)return MockAcknowledge::refused;
    // Invalidate the acknowledged request generation; readiness remains false.
    modes.stop();
    return MockAcknowledge::cleared_without_rearm;
}
}
