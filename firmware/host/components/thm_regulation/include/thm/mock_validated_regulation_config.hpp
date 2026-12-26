#pragma once
#include "thm/mock_regulation.hpp"
#include "thm/validated_config_contracts.hpp"
namespace thm {
// Always route through actual boundary, including mismatch: existing invalid
// generation handling inhibits and resets the numeric state.
[[nodiscard]] inline NumericBoundaryResult evaluate_with_validated_config(
    MockRegulationBoundary& regulation,NumericSnapshotInput input,
    MockValidatedConfigPort port) noexcept {
    input.config_generation=matched_mock_config_generation(port,input.config_generation);
    return regulation.evaluate(input);
}
}
