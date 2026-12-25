#pragma once
#include "thm/contracts.hpp"
namespace thm {
inline constexpr std::uint32_t regulation_mock_revision=1;
// Dimensionless synthetic arithmetic witness. No physical units, setpoint,
// actuator scale, coefficients or control-loop cadence selected.
struct NumericMockConfig {
    std::int32_t kp{};
    std::int32_t ki{};
    std::int32_t ceiling{};
    Tick max_interval{};
};
struct NumericMockInput {
    std::optional<Tick> now{};
    std::uint64_t generation{};
    bool eligible{};
    bool previous_request_denied{true};
    std::int32_t reference{};
    std::int32_t observation{};
};
enum class NumericStatus : std::uint8_t {
    invalid_config, invalid_input, inhibited, baseline, calculated_mock, terminal_clock
};
struct NumericMockResult {
    NumericStatus status{NumericStatus::inhibited};
    std::int32_t bounded_coordinate{};
    std::int64_t integral{};
    // Pure diagnostic numeric coordinate, never a physical request or permit.
};
}
