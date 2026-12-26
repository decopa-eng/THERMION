#pragma once
#include "thm/mock_modes.hpp"
#include "thm/validated_config_contracts.hpp"
namespace thm {
// Only existing owner validation can determine readiness. Config agreement
// is necessary, never sufficient; no intent submission or automatic rearm.
[[nodiscard]] inline ModeView observe_with_validated_config(
    MockModes& modes,ModeEvidence evidence,MockValidatedConfigPort port) noexcept {
    evidence.config_generation=matched_mock_config_generation(port,evidence.config_generation);
    if(!evidence.config_generation)evidence.safety_clear=false;
    return modes.observe(evidence);
}
}
