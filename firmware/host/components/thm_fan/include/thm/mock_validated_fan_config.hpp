#pragma once
#include "thm/mock_sampled_fan.hpp"
#include "thm/validated_config_contracts.hpp"
namespace thm {
// One copied provider observation, two independent identity comparisons.
// Invalid user context must not erase a valid protective assessment;
// mismatched protective configuration must not become a valid assessment.
[[nodiscard]] inline FanIntentView evaluate_with_validated_config(
    MockFan const& fan,ThermalMockContext context,ProtectiveCoolingAssessment protective,
    std::optional<Tick> protective_now,MockPolicySamplePort samples,
    MockSensorConfig const& sensor,MockValidatedConfigPort port) noexcept {
    auto const r=port.current();
    if(!r||!valid_mock_config_record(*r)||r->generation!=context.identity.config)
        context.identity.config=0;
    if(!r||!valid_mock_config_record(*r)||r->generation!=protective.config)
        protective.config=0;
    return evaluate_sampled_fan(fan,context,protective,protective_now,samples,sensor);
}
}
