#pragma once
#include "thm/mock_heater.hpp"
#include "thm/policy_sample_contracts.hpp"
namespace thm {
// Existing policy handles STOP and safety first. A valid sample can only
// preserve an already denied diagnostic intent, never grant authority.
[[nodiscard]] inline HeaterIntentView evaluate_sampled_heater(
    MockHeater const& heater,ThermalMockContext const& context,
    MockPolicySamplePort port,MockSensorConfig const& config) noexcept {
    auto out=heater.evaluate(context);
    if(out.disposition==IntentDisposition::recorded_denied&&
       (config.epoch!=context.identity.sensor||!coherent_mock_policy_sample(port,config,context.now)))
        return {IntentDisposition::prerequisites_missing,{}};
    return out;
}
}
