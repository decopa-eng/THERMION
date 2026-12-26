#pragma once
#include "thm/mock_runtime_regulation_request.hpp"
#include "thm/validated_config_contracts.hpp"
namespace thm {
// Opt-in request dispatch guard only. This is not a lifecycle supervisor or
// a continuous safety observation. A refused dispatch does not reset the
// regulation owner; the separate regulation consumer handles its own state.
[[nodiscard]] inline MockRegulationDispatchResult dispatch_with_validated_config(
    Runtime const& runtime,ClockPort clock,MockRegulationRequestPort request,
    NumericSnapshotInput const& input,MockValidatedConfigPort config) noexcept {
    if(runtime.state()!=Lifecycle::running)return {};
    if(!matched_mock_config_generation(config,input.config_generation))
        return {MockRegulationDispatch::invalid_context,{}};
    return dispatch_mock_regulation(runtime,clock,request,input);
}
}
