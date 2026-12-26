#pragma once
#include "thm/mock_sensor.hpp"
#include "thm/validated_config_contracts.hpp"
namespace thm {
// Expected generation is supplied by the serialized composition owner;
// MockSensor does not store a preference generation. No synthetic calibration
// or epoch mapping is derived from preferences. Refusal supplies no snapshot
// and does not mutate the sensor; this is not an epoch reset or time fault.
[[nodiscard]] inline std::optional<MockSnapshot> snapshot_with_validated_config(
    MockSensor& sensor,MockValidatedConfigPort port,std::uint64_t expected,
    std::optional<Tick> now) noexcept {
    if(!matched_mock_config_generation(port,expected))return {};
    return sensor.snapshot(now);
}
[[nodiscard]] inline std::optional<MockControlSnapshot> control_with_validated_config(
    MockSensor& sensor,MockValidatedConfigPort port,std::uint64_t expected,
    std::optional<Tick> now) noexcept {
    if(!matched_mock_config_generation(port,expected))return {};
    return sensor.control_snapshot(now);
}
}
