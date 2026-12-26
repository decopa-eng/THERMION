#pragma once
#include "thm/mock_sampled_heater.hpp"
#include "thm/validated_config_contracts.hpp"
namespace thm {
// No replacement of the context generation and no temperature inference.
[[nodiscard]] inline HeaterIntentView evaluate_with_validated_config(
    MockHeater const& heater,ThermalMockContext context,MockPolicySamplePort samples,
    MockSensorConfig const& sensor,MockValidatedConfigPort port) noexcept {
    context.identity.config=matched_mock_config_generation(port,context.identity.config);
    return evaluate_sampled_heater(heater,context,samples,sensor);
}
}
