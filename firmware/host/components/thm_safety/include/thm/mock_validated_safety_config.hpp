#pragma once
#include "thm/mock_safety.hpp"
#include "thm/validated_config_contracts.hpp"
namespace thm {
// Always evaluate the actual safety owner, including on missing or mismatched
// config. Preserve all other input fields; the existing config fault latches.
[[nodiscard]] inline MockSafetyDecision evaluate_with_validated_config(
    MockSafety& safety,MockSafetyInput input,MockValidatedConfigPort port) noexcept {
    input.config_generation=matched_mock_config_generation(port,input.config_generation);
    return safety.evaluate(input);
}
}
