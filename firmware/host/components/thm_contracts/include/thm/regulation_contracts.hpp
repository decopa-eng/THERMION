#pragma once
#include "thm/contracts.hpp"
#include "thm/sensor_contracts.hpp"
#include "thm/mode_contracts.hpp"
#include "thm/gate_contracts.hpp"
namespace thm {
inline constexpr std::uint32_t regulation_mock_revision=4;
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
struct NumericSnapshotConfig {
    NumericMockConfig numeric{};
    MockSensorConfig sensor{};
    std::uint64_t config_generation{};
};
struct NumericSnapshotInput {
    std::optional<Tick> now{};
    std::uint64_t config_generation{};
    ModeView mode{};
    MockControlSnapshot control{};
    std::int32_t reference{};
    bool safety_clear{};
    MockGateResult gate{};
};
enum class NumericBoundaryStatus : std::uint8_t {
    invalid_config, invalid_context, invalid_sample, replay_or_order,
    mode_ineligible, inhibited, terminal_clock
};
struct NumericBoundaryResult {
    NumericBoundaryStatus status{NumericBoundaryStatus::invalid_context};
    NumericMockResult numeric{};
};
}
