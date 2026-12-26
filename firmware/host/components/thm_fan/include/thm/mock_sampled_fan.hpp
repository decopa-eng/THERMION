#pragma once
#include "thm/mock_fan.hpp"
#include "thm/policy_sample_contracts.hpp"
namespace thm {
// User intent needs a coherent local sample; independent protective cooling
// assessment is not derived from user samples and is left unchanged.
[[nodiscard]] inline FanIntentView evaluate_sampled_fan(
    MockFan const& fan,ThermalMockContext const& context,
    ProtectiveCoolingAssessment const& protective,std::optional<Tick> protective_now,
    MockPolicySamplePort port,MockSensorConfig const& config) noexcept {
    auto out=fan.evaluate(context,protective,protective_now);
    if(out.user==IntentDisposition::recorded_denied&&
       (config.epoch!=context.identity.sensor||!coherent_mock_policy_sample(port,config,context.now)))
        out.user=IntentDisposition::prerequisites_missing;
    return out;
}
}
